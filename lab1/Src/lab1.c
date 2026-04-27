#include "main.h"
#include "stm32f0xx_hal.h"
#include <assert.h>
#include "gpio_lib.h"
#include "usart_lib.h"
#include <stdio.h>
#include <string.h>

// PC0: TCK, PC5: TMS, PC6: TDI, PC7: TDO, PC4: nRST, PC8 : JTRST
#define TCK_HIGH()  (GPIOC->BSRR = (1U << 0))
#define TCK_LOW()   (GPIOC->BSRR = (1U << (0 + 16)))

#define TMS_HIGH()  (GPIOC->BSRR = (1U << 5))
#define TMS_LOW()   (GPIOC->BSRR = (1U << (5 + 16)))
#define TMS_WRITE(b) do { if(b) TMS_HIGH(); else TMS_LOW(); } while(0)

#define TDI_HIGH()  (GPIOC->BSRR = (1U << 6))
#define TDI_LOW()   (GPIOC->BSRR = (1U << (6 + 16)))
#define TDI_WRITE(b) do { if(b) TDI_HIGH(); else TDI_LOW(); } while(0)

#define TDO_READ()  ((GPIOC->IDR & (1U << 7)) != 0)

#define nRST_HIGH()  (GPIOC->BSRR = (1U << 4))

#define nRST_LOW()   (GPIOC->BSRR = (1U << (4 + 16)))

#define JTRST_HIGH()  (GPIOC->BSRR = (1U << 8))
#define JTRST_LOW()   (GPIOC->BSRR = (1U << (8 + 16)))

// Pin definitions from BSDL
#define PB0_CONTROL   159
#define PB0_OUTPUT    158
#define PB0_INPUT     157

// Function Declaration

void            SystemClock_Config(void);
void            JTAG_GPIO_Init(void);
void            JTAG_Delay(void);
uint8_t         JTAG_Shift_Bit(uint8_t tms_bit, uint8_t tdi_bit);
void            JTAG_Scan_IR(uint32_t instruction, uint8_t num_bits);
uint32_t        JTAG_Scan_DR(uint32_t data_out, uint8_t num_bits);
void            JTAG_Scan_DR_Array(uint8_t *data_out, uint8_t *data_in, uint16_t num_bits);
uint32_t        JTAG_Read_IDCODE(void);
uint32_t        JTAG_Read_STM32F1_IDCODE(void);
void            JTAG_Read_Chain_IDCODEs(uint32_t *idcodes, uint8_t num_devices);
uint8_t         JTAG_Detect_Chain_Length(void);
void            JTAG_Init_Chain(void);
static uint8_t  get_bit_in_byte_array(const uint8_t *array, uint32_t bit_index);
static void     set_bit_in_byte_array(uint8_t *array,uint32_t bit_index, uint8_t value);
void            JTAG_Blink_F103_LED(void);
void            JTAG_Blink_F103_LED_Chain(uint8_t device_index, uint8_t controlBit, uint8_t outputBit, uint8_t inputBit);
void            JTAG_Scan_IR_Chain_VarLen(uint8_t target_tap, uint32_t instruction);
void            JTAG_Set_Chain(uint8_t device_index, uint8_t controlBit, uint8_t outputBit, uint8_t inputBit, uint8_t bitValue);
//void           JTAG_Check_Short(uint8_t device_index, uint8_t controlBit, uint8_t outputBit, uint8_t inputBit, uint8_t bitValue);
void JTAG_Check_Short(uint8_t device_index,
                      uint8_t controlBit,
                      uint8_t outputBit,
                      uint8_t inputBit);

void            cmd_help(void);
void            cmd_idcode(void);
void            set_board_0(void);
void            set_board_1(void);
void            is_shorted(void);
void            cmd_demo(void);
// ------------------------------------------------------------------------------------
// JTAG Chain Detection and Management

uint8_t  chain_length = 0;
uint32_t chain_idcodes[8];

// Each STM32F1 has 2 TAPs: DAP + Boundary Scan
#define TAPS_PER_STM32F1    2
#define STM32F1_DAP_IDCODE  0x3BA00477
#define STM32F1_BSR_IDCODE  0x16410041

typedef struct {
    uint32_t dap_idcode;
    uint32_t bsr_idcode;
    uint8_t  dap_tap_index; // position in chain
    uint8_t  bsr_tap_index;
} STM32F1_Device_t;

STM32F1_Device_t devices[4];
uint8_t num_physical_devices = 0;


const char* decode_device(uint32_t idcode) {
    switch(idcode) {
        case 0x16410041: return "STM32F103 confirmed";
        case 0x00000000: return "Error: TDO stuck LOW";
        case 0xFFFFFFFF: return "Error: TDO stuck HIGH";
        default:         return "Unknown device";
    }
}
// ---------------------------------------------------------------------

// ------------------------------------------------------------------------------------
/*
 * USART Terminal Command List
 * 
 * Pair a string with a function here to allow that function to be called
 * from the terminal.
 */
static const USART_CMD commands[] = {
  {"help",      USART_CMD_HELP, "List all terminal commands."},
  {"idcode",    cmd_idcode,     "Retrieve IDCODE from connected device."},
  {"setboard0", set_board_0,    "Blink the LED on board 0"},
  {"setboard1", set_board_1,    "Blink the LED on board 1"},
  {"short",     is_shorted,     "Is PB0 and PB1 shorted"},
  {"demo",      cmd_demo,       "Enter project demonstration mode."}
};

uint8_t commands_count = sizeof(commands)/sizeof(commands[0]);

// ------------------------------------------------------------------------------------

// JTAG TAP State Machine Definitions
typedef enum {
    TAP_TEST_LOGIC_RESET = 0,
    TAP_RUN_TEST_IDLE,
    TAP_SELECT_DR_SCAN,
    TAP_CAPTURE_DR,
    TAP_SHIFT_DR,
    TAP_EXIT1_DR,
    TAP_PAUSE_DR,
    TAP_EXIT2_DR,
    TAP_UPDATE_DR,
    TAP_SELECT_IR_SCAN,
    TAP_CAPTURE_IR,
    TAP_SHIFT_IR,
    TAP_EXIT1_IR,
    TAP_PAUSE_IR,
    TAP_EXIT2_IR,
    TAP_UPDATE_IR
} JTAG_State_t;

// Global variable to track
JTAG_State_t current_tap_state = TAP_TEST_LOGIC_RESET;

void JTAG_Target_Reset(void);

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void){
  
  HAL_Init();
  SystemClock_Config();

  RCC->AHBENR |= RCC_AHBENR_GPIOBEN; //set IOPCEN bit 
  HAL_RCC_GPIOC_CLK_Enable();

  InitLEDs();
  USART_Init(PB10_PB11, 115200);
  USART_CMD_REG(commands, commands_count);

  JTAG_GPIO_Init();
  HAL_Delay(1000);

  while (1)
  {
  }
}

void JTAG_Target_Reset(void)
{
    nRST_LOW();
    HAL_Delay(20);
    nRST_HIGH();
    HAL_Delay(20);
}

//------------------SET-UP AND CORE FUNCTION---------------------------------------------

// JTAG Delay Function, 20 is enough for 1MHz
void JTAG_Delay(void){
    for(volatile uint32_t i = 0; i < 300 ; i++) {
        __NOP(); 
    }
}

// JTAG GPIO Init
void JTAG_GPIO_Init(void) {
    // Enable RCC Clock for GPIOC
    RCC->AHBENR |= RCC_AHBENR_GPIOCEN;

    // Clear MODER bits for PC0, PC3, PC4, PC5, PC6, PC8 and PC7
    GPIOC->MODER &= ~((3U << (0 * 2)) | (3U << (3 * 2)) | (3U << (4 * 2)) | (3U << (5 * 2)) | (3U << (6 * 2))| (3U << (7 * 2)) | (3U << (8 * 2)));

    // PC0(TCK), PC5(TMS), PC6(TDI), PC4(nRST), PC8 (JTRST) Set to General Output (01)
    // PC7(TDO) remains Input (00)
    GPIOC->MODER |= ((1U << (0 * 2)) | (1U << (5 * 2)) | (1U << (6 * 2)) | (1U << (4 * 2)) | (1U << (8   * 2)));

    // OTYPER
    // PC0, PC5, PC6, PC8 to Push-Pull (Reset state)
    // PC4 (nRST) Open-drain (Protect board)
    GPIOC->OTYPER &= ~((1U << 0) | (1U << 5) | (1U << 6) | (1U << 8)); 
    GPIOC->OTYPER |= (1U << 4);

    // OSPEEDR
    // PC0, PC5, PC6, PC8 Set to High-speed (11)
    GPIOC->OSPEEDR |= ((3U << (0 * 2)) | (3U << (5 * 2)) | (3U << (6 * 2)) | (3U << (8 * 2)));

    // PUPDR
    // Clear pull-up/down resistors for the pins we are using
    GPIOC->PUPDR &= ~((3U << (0 * 2)) | (3U << (7 * 2)) | (3U << (4 * 2)) | (3U << (5 * 2)) | (3U << (6 * 2)) | (3U << (8 * 2)));
    // PC7(TDO) and PC4(nRST) Set to pull-up (01)
    GPIOC->PUPDR |= ((1U << (7 * 2)) | (1U << (4 * 2)));

    // Init state: TMS=1, TCK=0, TDI=0, nRST=1, JTRST=1
    // Note: TMS is now bit 5, TDI is now bit 6
    GPIOC->BSRR = (1U << 5) | (1U << 4) | (1U << 8);  // Set PC5(TMS), PC4(nRST) and PC8(JTRST) High
    GPIOC->BSRR = (1U << (0 + 16)) | (1U << (6 + 16)); // Reset PC0(TCK) and PC6(TDI) Low
}

// JTAG Shift Function
uint8_t JTAG_Shift_Bit(uint8_t tms_bit, uint8_t tdi_bit) {
    uint8_t tdo_bit;

    // Setup Phase
    // Master change data in TMS and TDI at TCK low
    TCK_LOW();                   
    TMS_WRITE(tms_bit);          
    TDI_WRITE(tdi_bit);          

    // T_setup
    JTAG_Delay();                

    // Hold Phase
    // TCK stay High to sample TMS and TDI
    TCK_HIGH();                  

    // Hold the state, wait for TDO stable (T_hold)
    JTAG_Delay();                

    // Read TDO at TCK high
    tdo_bit = TDO_READ();        

    TCK_LOW();
    return tdo_bit;
}

// JTAG TAP controller functions
// Forces the target TAP controller into Test-Logic-Reset
void JTAG_Reset_TAP(void) {
    // 5 consecutive TMS=1 clocks guarantees a reset from any unknown state
    for (int i = 0; i < 5; i++) {
        JTAG_Shift_Bit(1, 0); 
    }
    current_tap_state = TAP_TEST_LOGIC_RESET;

    // Immediately drop into Idle state (TMS=0)
    JTAG_Shift_Bit(0, 0); 
    current_tap_state = TAP_RUN_TEST_IDLE;
}

void set_bit_in_byte_array(uint8_t *array, uint32_t bit_index, uint8_t value) {
    uint32_t byte_index = bit_index / 8;
    uint32_t bit_position = bit_index % 8;

    if (value) {
        array[byte_index] |= (1U << bit_position);
    } else {
        array[byte_index] &= ~(1U << bit_position);
    }
}

 uint8_t get_bit_in_byte_array(const uint8_t *array, uint32_t bit_index) {
    uint32_t byte_index = bit_index / 8;
    uint32_t bit_position = bit_index % 8;

    return (array[byte_index] >> bit_position) & 1U;
}

static void toggle_bit_in_byte_array(uint8_t *array, uint32_t bit_index){
    uint8_t flippedBit = !get_bit_in_byte_array(array, bit_index);
    set_bit_in_byte_array(array, bit_index, flippedBit);
}



//-------- Terminal command implementations -------------------------------------------------

void cmd_idcode(void) {
    JTAG_Init_Chain();
}

void set_board_0(void) {
        JTAG_Init_Chain();
     if (num_physical_devices == 0) {
         USART_Print("Run idcode first");
         return;
     }

    JTAG_Set_Chain(0, PB0_CONTROL, PB0_OUTPUT, PB0_INPUT, 1);
}

void set_board_1(void) {
        JTAG_Init_Chain();
     if (num_physical_devices == 0) {
         USART_Print("Run idcode first");
         return;
     }

    JTAG_Set_Chain(1, PB0_CONTROL, PB0_OUTPUT, PB0_INPUT, 1);
}

void is_shorted(void)
{
    JTAG_Init_Chain();
    JTAG_Check_Short(0, PB0_CONTROL, PB0_OUTPUT, PB0_INPUT);
}

// -------------------SINGLE DEVICE BASIC FUNCTIONS------------------

uint32_t JTAG_Read_STM32F1_IDCODE(void) {
    JTAG_Reset_TAP();

    nRST_LOW();
    // IR Scan (9 bits total)
    // Combined 9-bit opcode: (0x01 << 4) | 0x0F = 0x1F
    JTAG_Scan_IR(0x1F, 9);

    uint32_t idcode = 0;

    JTAG_Shift_Bit(1, 0); // Idle -> Select-DR-Scan
    JTAG_Shift_Bit(0, 0); // Select-DR-Scan -> Capture-DR
    JTAG_Shift_Bit(0, 0); // Capture-DR -> Shift-DR

    JTAG_Shift_Bit(0, 0);

    for (int i = 0; i < 32; i++) {
        uint8_t tms = (i == 31) ? 1 : 0; // Exit shift on last bit
        uint8_t tdo = JTAG_Shift_Bit(tms, 0);
        if (tdo) {
            idcode |= (1U << i);
        }
    }

    // Return to Idle
    JTAG_Shift_Bit(1, 0); // Exit1-DR -> Update-DR
    JTAG_Shift_Bit(0, 0); // Update-DR -> Idle

    return idcode;
}

// Scans an instruction into the Target's Instruction Register (IR)
void JTAG_Scan_IR(uint32_t instruction, uint8_t num_bits) {
    // 1. Navigate from Idle to Shift-IR
    JTAG_Shift_Bit(1, 0); // Idle -> Select-DR-Scan
    JTAG_Shift_Bit(1, 0); // Select-DR-Scan -> Select-IR-Scan
    JTAG_Shift_Bit(0, 0); // Select-IR-Scan -> Capture-IR
    JTAG_Shift_Bit(0, 0); // Capture-IR -> Shift-IR
    current_tap_state = TAP_SHIFT_IR;

    // Shift the bits (LSB first)
    for (int i = 0; i < num_bits; i++) {
        // Extract the current lowest bit of the instruction to send on TDI
        uint8_t tdi_bit = (instruction >> i) & 1;

        // Set TMS=1 on the very last bit to exit the shift state
        uint8_t tms_bit = (i == (num_bits - 1)) ? 1 : 0;

        JTAG_Shift_Bit(tms_bit, tdi_bit); 
    }

    // Navigate from Exit1-IR back to Idle
    current_tap_state = TAP_EXIT1_IR;
    JTAG_Shift_Bit(1, 0); // Exit1-IR -> Update-IR
    JTAG_Shift_Bit(0, 0); // Update-IR -> Idle
    current_tap_state = TAP_RUN_TEST_IDLE;
}

// Scans data into and out of the Target's Data Register (DR)
uint32_t JTAG_Scan_DR(uint32_t data_out, uint8_t num_bits) {
  uint32_t data_in = 0;
  JTAG_Shift_Bit(1, 0); // Idle -> Select-DR-Scan
  JTAG_Shift_Bit(0, 0); // Select-DR-Scan -> Capture-DR
  JTAG_Shift_Bit(0, 0); // Capture-DR -> Shift-DR

    for (int i = 0; i < num_bits; i++) {
        uint8_t tdi_bit = (data_out >> i) & 1;
        uint8_t tms_bit = (i == (num_bits - 1)) ? 1 : 0; 
        uint8_t tdo_bit = JTAG_Shift_Bit(tms_bit, tdi_bit); 
        if (tdo_bit) {
            data_in |= (1U << i); 
        }
    }
    JTAG_Shift_Bit(1, 0); // Exit1-DR -> Update-DR
    JTAG_Shift_Bit(0, 0); // Update-DR -> Idle
    return data_in;
}

// Scan DR for array
void JTAG_Scan_DR_Array(uint8_t *data_out, uint8_t *data_in, uint16_t num_bits) {
    JTAG_Shift_Bit(1, 0); // Idle -> Select-DR-Scan
    JTAG_Shift_Bit(0, 0); // Select-DR-Scan -> Capture-DR
    JTAG_Shift_Bit(0, 0); // Capture-DR -> Shift-DRtdi

    if (data_in != NULL) {
        memset(data_in, 0, (num_bits + 7) / 8);
    }

    for (uint16_t i = 0; i < num_bits; i++) {
        uint16_t byte_idx = i / 8;
        uint8_t bit_idx = i % 8;

        uint8_t tdi_bit = (data_out[byte_idx] >> bit_idx) & 1;
        uint8_t tms_bit = (i == (num_bits - 1)) ? 1 : 0; 
        uint8_t tdo_bit = JTAG_Shift_Bit(tms_bit, tdi_bit);

        if (data_in != NULL && tdo_bit) {
            data_in[byte_idx] |= (1U << bit_idx);
        }
    }
    
    JTAG_Shift_Bit(1, 0); // Exit1-DR -> Update-DR
    JTAG_Shift_Bit(0, 0); // Update-DR -> Idle
}

void JTAG_Blink_F103_LED(void) {
    const uint8_t controlBit = 160;   // PB0 control
    const uint8_t outputBit  = 159;   // PB0 output
    const uint16_t bsrLen    = 233;

    uint8_t bsr_data[((bsrLen - 1) + 7) / 8];

    memset(bsr_data, 0xFF, sizeof(bsr_data));   // safe state

    nRST_LOW();
    JTAG_Reset_TAP();

    set_bit_in_byte_array(bsr_data, controlBit, 0);  // enable
    set_bit_in_byte_array(bsr_data, outputBit, 1);   // PB0 HIGH

    // Use the combined 9-bit opcode
    JTAG_Scan_IR(0x2F, 9);                           // SAMPLE/PRELOAD
    JTAG_Scan_DR_Array(bsr_data, NULL, bsrLen);

    JTAG_Scan_IR(0x0F, 9);                           // EXTEST
    JTAG_Scan_DR_Array(bsr_data, NULL, bsrLen);      // apply HIGH 

    uint8_t rd_data[((bsrLen - 1) + 7) / 8];

    while (1) {
        // Drive LOW, then read it back
        set_bit_in_byte_array(bsr_data, outputBit, 0);
        JTAG_Scan_DR_Array(bsr_data, NULL, bsrLen);     // apply LOW
        JTAG_Scan_DR_Array(bsr_data, rd_data, bsrLen);  // NOW capture settled input

        uint8_t pb0_in_low = get_bit_in_byte_array(rd_data, 158); // input bit
        USART_Print("PB0 input after LOW applied = %u", pb0_in_low);

        for (int i = 120; i < 200; i++) {
            uint8_t val = get_bit_in_byte_array(rd_data, i);
            USART_Print("bit %d = %u", i, val);
        }

        // Drive HIGH, then read it back
        set_bit_in_byte_array(bsr_data, outputBit, 1);
        JTAG_Scan_DR_Array(bsr_data, NULL, bsrLen);     // apply HIGH
        JTAG_Scan_DR_Array(bsr_data, rd_data, bsrLen);  // sample HIGH

        uint8_t pb0_in_high = get_bit_in_byte_array(rd_data, 157);
        USART_Print("PB0 input after HIGH applied = %u", pb0_in_high);

        for (int i = 120; i < 200; i++) {
            uint8_t val = get_bit_in_byte_array(rd_data, i);
            USART_Print("bit %d = %u", i, val);
        }
    }
}

// -----------------MULTIPLE DEVICE CHAIN----------------

// JTAG Scan IR for specific device in chain, BYPASS for others

void JTAG_Read_Chain_IDCODEs(uint32_t *idcodes, uint8_t num_devices) {
    JTAG_Reset_TAP();

    for (int device = 0; device < num_devices; device++) {
        // Navigate to Shift-IR on first device only
        if (device == 0) {
            JTAG_Shift_Bit(1, 0); // Idle -> Select-DR-Scan
            JTAG_Shift_Bit(1, 0); // -> Select-IR-Scan
            JTAG_Shift_Bit(0, 0); // -> Capture-IR
            JTAG_Shift_Bit(0, 0); // -> Shift-IR
        }

        // Send 0x1F(the instruction for idcode) (9 bits) per device
        for (int i = 0; i < 9; i++) {
            uint8_t tdi = (0x1F >> i) & 1;
            uint8_t tms = (device == num_devices-1 && 
                           i == 8) ? 1 : 0;
            JTAG_Shift_Bit(tms, tdi);
        }
    }

    JTAG_Shift_Bit(1, 0); // Exit1-IR -> Update-IR
    JTAG_Shift_Bit(0, 0); // Update-IR -> Idle

    // DR scan to read IDCODEs back, 32 bits per device
    JTAG_Shift_Bit(1, 0); // Idle -> Select-DR-Scan
    JTAG_Shift_Bit(0, 0); // -> Capture-DR
    JTAG_Shift_Bit(0, 0); // -> Shift-DR

    JTAG_Shift_Bit(0, 0);

    for (int device = 0; device < num_devices; device++) {
        idcodes[device] = 0;
        for (int i = 0; i < 32; i++) {
            uint8_t tms = (device == num_devices-1 && 
                           i == 31) ? 1 : 0;
            uint8_t tdo = JTAG_Shift_Bit(tms, 0);
            if (tdo) {
                idcodes[device] |= (1U << i);
            }
        }
    }

    JTAG_Shift_Bit(1, 0); // Exit1-DR -> Update-DR
    JTAG_Shift_Bit(0, 0); // Update-DR -> Idle
}

// Returns number of devices found and populates global chain_idcodes array, 
// Also checks how long the chain is.
uint8_t JTAG_Detect_Chain_Length(void) {
    JTAG_Reset_TAP();

    JTAG_Shift_Bit(1, 0);
    JTAG_Shift_Bit(0, 0);
    JTAG_Shift_Bit(0, 0);

    uint8_t num_devices = 0;

    for (int device = 0; device < 8; device++) {
        uint32_t idcode = 0;

        for (int i = 0; i < 32; i++) {
            uint8_t tdo = JTAG_Shift_Bit(0, 0);
            if (tdo) {
                idcode |= (1U << i);
            }
        }

        // We have three ways to detect the end of a chain.
        if (idcode == 0x00000000 || // TDO stuck LOW, which means no more devices or a wiring issue
            idcode == 0xFFFFFFFF || // TDO stuck HIGH, which also means no more devices or a wiring issue
            (idcode & 0x1) == 0) {  // bit 0 of IDCODE is always 1 for valid devices, so if we see a 0 that's also an invalid IDCODE
            break;
        }

        // Store directly into global array
        chain_idcodes[num_devices] = idcode;
        num_devices++;
    }

    JTAG_Shift_Bit(1, 0);
    JTAG_Shift_Bit(1, 0);
    JTAG_Shift_Bit(0, 0);

    return num_devices;
}


void JTAG_Init_Chain(void) {
    nRST_LOW();

    chain_length = JTAG_Detect_Chain_Length();
    USART_Print("Total TAPs in chain: %u", chain_length);

    if (chain_length == 0) {
        USART_Print("No devices found");
        nRST_HIGH();
        return;
    }

    // Parse TAPs into physical devices
    // Each STM32F1 appears as DAP then BSR, so look for those pairs in the IDCODE list
    num_physical_devices = 0;
    for (int i = 0; i < chain_length - 1; i++) {
        if (chain_idcodes[i]   == STM32F1_DAP_IDCODE &&
            chain_idcodes[i+1] == STM32F1_BSR_IDCODE) {            
            
            devices[num_physical_devices].dap_idcode  = chain_idcodes[i];
            devices[num_physical_devices].bsr_idcode  = chain_idcodes[i+1];
            devices[num_physical_devices].dap_tap_index = i;
            devices[num_physical_devices].bsr_tap_index = i+1;
            num_physical_devices++;
            i++; // skip the BSR TAP we just consumed
        }
    }

    USART_Print("Physical devices found: %u", num_physical_devices);
    for (int i = 0; i < num_physical_devices; i++) {
        USART_Print("Board %d: DAP@tap%d BSR@tap%d", 
                     i,
                     devices[i].dap_tap_index,
                     devices[i].bsr_tap_index);
        USART_Print("Board %d: %s", i, decode_device(devices[i].bsr_idcode));
    }

}

void JTAG_Blink_F103_LED_Chain(uint8_t device_index, 
                                uint8_t controlBit,
                                uint8_t outputBit,
                                uint8_t inputBit) {

    uint8_t bsr_tap       = devices[device_index].bsr_tap_index;
    uint8_t bypass_before = bsr_tap;
    uint8_t bypass_after  = chain_length - 1 - bsr_tap;
    uint16_t bsr_len      = 232; // from BSDL
    uint16_t total_bits   = bypass_before + bsr_len + bypass_after;

    USART_Print("bsr_tap=%u bypass_before=%u bypass_after=%u total=%u",
                  bsr_tap, bypass_before, bypass_after, total_bits);

    // Allocate full chain arrays
    uint8_t bsr_data[( bsr_len    + 7) / 8];
    uint8_t rd_data [(  bsr_len   + 7) / 8];
    uint8_t chain_out[(total_bits + 7) / 8];
    uint8_t chain_in [( total_bits + 7) / 8];

    // Helper to rebuild chain_out from bsr_data with bypass padding
    #define BUILD_CHAIN() do { \
        memset(chain_out, 0xFF, sizeof(chain_out)); \
        for (uint16_t _i = 0; _i < bsr_len; _i++) { \
            uint8_t _b = get_bit_in_byte_array(bsr_data, _i); \
            set_bit_in_byte_array(chain_out, bypass_before + _i, _b); \
        } \
    } while(0)

    // Helper to extract bsr data from chain_in after a DR scan
    #define EXTRACT_CHAIN() do { \
        memset(rd_data, 0, sizeof(rd_data)); \
        for (uint16_t _i = 0; _i < bsr_len; _i++) { \
            uint8_t _b = get_bit_in_byte_array(chain_in, bypass_before + _i); \
            set_bit_in_byte_array(rd_data, _i, _b); \
        } \
    } while(0)

    // Safe initial state - all output drivers disabled
    memset(bsr_data, 0xFF, sizeof(bsr_data));
    set_bit_in_byte_array(bsr_data, controlBit, 0); // enable driver
    set_bit_in_byte_array(bsr_data, outputBit,  1); // start HIGH

    // IR: SAMPLE/PRELOAD to target BSR TAP, BYPASS all others
    // Use correct IR lengths per TAP type
    JTAG_Scan_IR_Chain_VarLen(bsr_tap, 0x02);
    BUILD_CHAIN();
    JTAG_Scan_DR_Array(chain_out, NULL, total_bits);

    // IR: EXTEST - take over pins
    JTAG_Scan_IR_Chain_VarLen(bsr_tap, 0x00);
    BUILD_CHAIN();
    JTAG_Scan_DR_Array(chain_out, NULL, total_bits);

    while (1) {
        // Drive LOW
        set_bit_in_byte_array(bsr_data, outputBit, 0);
        BUILD_CHAIN();
        JTAG_Scan_DR_Array(chain_out, NULL, total_bits);

        // Read back - capture settled input
        memset(chain_in, 0, sizeof(chain_in));
        JTAG_Scan_DR_Array(chain_out, chain_in, total_bits);
        EXTRACT_CHAIN();

        uint8_t input_low = get_bit_in_byte_array(rd_data, inputBit);
        USART_Print("Input after LOW = %u", input_low);

        // Drive HIGH
        set_bit_in_byte_array(bsr_data, outputBit, 1);
        BUILD_CHAIN();
        JTAG_Scan_DR_Array(chain_out, NULL, total_bits);

        // Read back
        memset(chain_in, 0, sizeof(chain_in));
        JTAG_Scan_DR_Array(chain_out, chain_in, total_bits);
        EXTRACT_CHAIN();

        uint8_t input_high = get_bit_in_byte_array(rd_data, inputBit);
        USART_Print("Input after HIGH = %u", input_high);
    }
}

void JTAG_Scan_IR_Chain_VarLen(uint8_t target_tap, uint32_t instruction) {
    // IR length per TAP based on detected IDCODEs
    // DAP = 4 bits, BSR = 5 bits
    uint8_t ir_lengths[8] = {0};
    for (int i = 0; i < chain_length; i++) {
        ir_lengths[i] = (chain_idcodes[i] == STM32F1_DAP_IDCODE) ? 4 : 5;
    }

    JTAG_Shift_Bit(1, 0); // Idle -> Select-DR-Scan
    JTAG_Shift_Bit(1, 0); // -> Select-IR-Scan
    JTAG_Shift_Bit(0, 0); // -> Capture-IR
    JTAG_Shift_Bit(0, 0); // -> Shift-IR

    for (int tap = 0; tap < chain_length; tap++) {
        uint8_t len = ir_lengths[tap];
        for (int bit = 0; bit < len; bit++) {
            uint8_t tdi = (tap == target_tap) ? 
                          ((instruction >> bit) & 1) : 1;
            uint8_t tms = (tap == chain_length-1 && 
                           bit == len-1) ? 1 : 0;
            JTAG_Shift_Bit(tms, tdi);
        }
    }

    JTAG_Shift_Bit(1, 0); // Exit1-IR -> Update-IR
    JTAG_Shift_Bit(0, 0); // Update-IR -> Idle
}

void JTAG_Set_Chain(uint8_t device_index, 
                    uint8_t controlBit,
                    uint8_t outputBit,
                    uint8_t inputBit,
                    uint8_t bitValue) {

    if(bitValue != 1 && bitValue != 0) {
        USART_Print("Invalid bitValue, must be high (1), or low (0)!");
        return;
    }

    uint8_t bsr_tap       = devices[device_index].bsr_tap_index;
    uint8_t bypass_before = bsr_tap;
    uint8_t bypass_after  = chain_length - 1 - bsr_tap;
    uint16_t bsr_len      = 232; // from BSDL
    uint16_t total_bits   = bypass_before + bsr_len + bypass_after;

    // Allocate full chain arrays
    uint8_t bsr_data[( bsr_len    + 7) / 8];
    uint8_t rd_data [(  bsr_len   + 7) / 8];
    uint8_t chain_out[(total_bits + 7) / 8];
    uint8_t chain_in [( total_bits + 7) / 8];

    //         for (int i = 120; i < 200; i++) {
    //     uint8_t val = get_bit_in_byte_array(bsr_data, i);
    //     USART_Print("bit %d = %u", i, val);
    // }

    // Helper to rebuild chain_out from bsr_data with bypass padding
    #define BUILD_CHAIN() do { \
        memset(chain_out, 0xFF, sizeof(chain_out)); \
        for (uint16_t _i = 0; _i < bsr_len; _i++) { \
            uint8_t _b = get_bit_in_byte_array(bsr_data, _i); \
            set_bit_in_byte_array(chain_out, bypass_before + _i, _b); \
        } \
    } while(0)

    // Helper to extract bsr data from chain_in after a DR scan
    #define EXTRACT_CHAIN() do { \
        memset(rd_data, 0, sizeof(rd_data)); \
        for (uint16_t _i = 0; _i < bsr_len; _i++) { \
            uint8_t _b = get_bit_in_byte_array(chain_in, bypass_before + _i); \
            set_bit_in_byte_array(rd_data, _i, _b); \
        } \
    } while(0)

    // Safe initial state - all output drivers disabled
    memset(bsr_data, 0x00, sizeof(bsr_data));
    set_bit_in_byte_array(bsr_data, controlBit, 0); // enable driver
    set_bit_in_byte_array(bsr_data, outputBit,  1); // start HIGH

    // IR: SAMPLE/PRELOAD to target BSR TAP, BYPASS all others
    // Use correct IR lengths per TAP type
    JTAG_Scan_IR_Chain_VarLen(bsr_tap, 0x02);
    BUILD_CHAIN();
    JTAG_Scan_DR_Array(chain_out, NULL, total_bits);

    // IR: EXTEST - take over pins
    JTAG_Scan_IR_Chain_VarLen(bsr_tap, 0x00);
    BUILD_CHAIN();
    JTAG_Scan_DR_Array(chain_out, NULL, total_bits);

    
    // Drive LOW
    set_bit_in_byte_array(bsr_data, outputBit, bitValue);
    BUILD_CHAIN();
    JTAG_Scan_DR_Array(chain_out, NULL, total_bits);

    // Read back - capture settled input
    memset(chain_in, 0, sizeof(chain_in));
    JTAG_Scan_DR_Array(chain_out, chain_in, total_bits);
    EXTRACT_CHAIN();

    uint8_t new_pin_value = get_bit_in_byte_array(rd_data, inputBit);
    USART_Print("Value of input bit %u is now %u", inputBit, new_pin_value);

    // for (int i = 120; i < 200; i++) {
    //     uint8_t val = get_bit_in_byte_array(chain_out, i);
    //     USART_Print("bit %d = %u", i, val);
    // }
}

void JTAG_Check_Short(uint8_t device_index,
                      uint8_t controlBit,
                      uint8_t outputBit,
                      uint8_t inputBit) {

//JTAG_Set_Chain(device_index, controlBit, outputBit, inputBit, 1);

    

    uint8_t bsr_tap       = devices[device_index].bsr_tap_index;
    uint8_t bypass_before = bsr_tap;
    uint8_t bypass_after  = chain_length - 1 - bsr_tap;
    uint16_t bsr_len      = 232;
    uint16_t total_bits   = bypass_before + bsr_len + bypass_after;

    uint8_t bsr_data  [(bsr_len    + 7) / 8];
    uint8_t rd_data   [(bsr_len    + 7) / 8];
    uint8_t chain_out [(total_bits + 7) / 8];
    uint8_t chain_in  [(total_bits + 7) / 8];

    #define BUILD_CHAIN() do { \
        memset(chain_out, 0xFF, sizeof(chain_out)); \
        for (uint16_t _i = 0; _i < bsr_len; _i++) { \
            uint8_t _b = get_bit_in_byte_array(bsr_data, _i); \
            set_bit_in_byte_array(chain_out, bypass_before + _i, _b); \
        } \
    } while(0)

    #define EXTRACT_CHAIN() do { \
        memset(rd_data, 0, sizeof(rd_data)); \
        for (uint16_t _i = 0; _i < bsr_len; _i++) { \
            uint8_t _b = get_bit_in_byte_array(chain_in, bypass_before + _i); \
            set_bit_in_byte_array(rd_data, _i, _b); \
        } \
    } while(0)

    // Safe state - enable driver, start low
    memset(bsr_data, 0xFF, sizeof(bsr_data));
    set_bit_in_byte_array(bsr_data, controlBit, 0);
    set_bit_in_byte_array(bsr_data, outputBit,  0);

    // Enter EXTEST
    JTAG_Scan_IR_Chain_VarLen(bsr_tap, 0x02);
    BUILD_CHAIN();
    JTAG_Scan_DR_Array(chain_out, NULL, total_bits);
    JTAG_Scan_IR_Chain_VarLen(bsr_tap, 0x00);
    BUILD_CHAIN();
    JTAG_Scan_DR_Array(chain_out, NULL, total_bits);

    // --- Test 1: Drive LOW, read back ---
    set_bit_in_byte_array(bsr_data, outputBit, 0);
    BUILD_CHAIN();
    JTAG_Scan_DR_Array(chain_out, NULL, total_bits);

    

    memset(chain_in, 0, sizeof(chain_in));
    JTAG_Scan_DR_Array(chain_out, chain_in, total_bits);
    EXTRACT_CHAIN();
    uint8_t read_low = get_bit_in_byte_array(rd_data, 154);

    // --- Test 2: Drive HIGH, read back ---
    set_bit_in_byte_array(bsr_data, outputBit, 1);
    BUILD_CHAIN();
    JTAG_Scan_DR_Array(chain_out, NULL, total_bits);

    memset(chain_in, 0, sizeof(chain_in));
    JTAG_Scan_DR_Array(chain_out, chain_in, total_bits);
    EXTRACT_CHAIN();
    uint8_t read_high = get_bit_in_byte_array(rd_data, 154);

    USART_Print("read_low=%u read_high=%u", read_low, read_high);

    // Short confirmed only if input follows output in BOTH directions
    if (read_low == 0 && read_high == 1) {
        USART_Print("Short detected between outputBit %u and inputBit %u!", 
                    outputBit, inputBit);
    } else {
        USART_Print("No short detected. Low=%u High=%u", read_low, read_high);
    }
}

// ------------- DEMO FUNCTIONS --------------------------

uint8_t DEMO_MODE = 0; // 0 or 1
uint8_t demo_step = 0; // 0-n steps

typedef struct {
    const char *next_cmd;   // The command we're waiting to receive.
    const char *message;    // This current step's message
} DEMO_STEP_LIST;

static const DEMO_STEP_LIST demo_steps[] = {
    {"idcode",      "\r\nEnter 'idcode' to read the ID Code of the attached device."},
    {"set board 0", "\r\nEnter 'setboard 0' to set a pin on board 0."},
    {"set board 1", "\r\nEnter 'setboard 1' to set a pin on board 1."},
    {"test short",  "\r\nEnter 'short' to check for shorts."}
};

/*
 * Prints a cute demo header banner to show we're in demo mode.
 */
void demo_header(void) {
    USART_Clear();
    USART_Print("================================");
    USART_Print("=     STM32F072 JTAG DEMO      =");
    USART_Print("================================");
    USART_Print("");
}

/*
 * Initiates demo mode, changing the header and printing demo instructions.
 */
void cmd_demo() {
    DEMO_MODE = 1;
    demo_header();
    USART_Print(demo_steps[demo_step].message);
}

/*
 * Modified USART_Execute with demo mode functionality:
 *
 * - Prints demo header
 * - Advances demo step when correct command is entered
 * - Prints demo message
 */
void USART_Execute(char *input)
{
    if (DEMO_MODE) demo_header();

    for (uint16_t i = 0; i < commands_count; i++) {
        if (strcmp(input, commands[i].name) == 0) { // Valid command

            if (DEMO_MODE) {
                if (strcmp(input, demo_steps[demo_step].next_cmd) == 0) {
                    demo_step++;
                }

                USART_Print("%s\r\n", demo_steps[demo_step].message);
            }
            commands[i].function();
            memset(input, 0, sizeof(input));
            USART_Prompt();
            return;
        }
    }

    USART_Print("Invalid command: %s", input);
    memset(input, 0, sizeof(input));
    USART_Prompt();
}

// ------------- CONFIG AND ERROR HANDLER ----------------

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* User can add their own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
}

void HAL_RCC_GPIOC_CLK_Enable()
{
  RCC->AHBENR |= RCC_AHBENR_GPIOCEN; //set IOPCEN bit 
}

#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* User can add their own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
}
#endif /* USE_FULL_ASSERT */