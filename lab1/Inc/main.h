#include "stdint.h"
#include "usart_lib.h"   // <-- Must be before any use of USART_CMD

#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

void Error_Handler(void);

#ifdef __cplusplus
}
#endif

// JTAG Protocol Functions
void     JTAG_GPIO_Init(void);
void     JTAG_Delay(void);
uint8_t  JTAG_Shift_Bit(uint8_t tms_bit, uint8_t tdi_bit);
void     JTAG_Scan_IR(uint32_t instruction, uint8_t num_bits);
uint32_t JTAG_Scan_DR(uint32_t data_out, uint8_t num_bits);
void     JTAG_Scan_DR_Array(uint8_t *data_out, uint8_t *data_in, uint16_t num_bits);
uint32_t JTAG_Read_IDCODE(void);
uint32_t JTAG_Read_STM32F1_IDCODE(void);
void     JTAG_Read_Chain_IDCODEs(uint32_t *idcodes, uint8_t num_devices);
uint8_t  JTAG_Detect_Chain_Length(void);
void     JTAG_Init_Chain(void);
void     JTAG_Blink_F103_LED(void);
void     JTAG_Blink_F103_LED_Chain(uint8_t device_index, uint8_t controlBit, uint8_t outputBit, uint8_t inputBit);
void     JTAG_Scan_IR_Chain_VarLen(uint8_t target_tap, uint32_t instruction);
void     JTAG_Set_Chain(uint8_t device_index, uint8_t controlBit, uint8_t outputBit, uint8_t inputBit, uint8_t bitValue);
void     JTAG_Check_Short(uint8_t device_index, uint8_t controlBit, uint8_t outputBit, uint8_t inputBit);
void     JTAG_Target_Reset(void);

// Helper Functions
uint8_t  get_bit_in_byte_array(const uint8_t *array, uint32_t bit_index);
void     set_bit_in_byte_array(uint8_t *array, uint32_t bit_index, uint8_t value);
void     toggle_bit_in_byte_array(uint8_t *array, uint32_t bit_index);
void     HAL_RCC_GPIOC_CLK_Enable();
void     SystemClock_Config(void);

// USART Command Function Declarations
void     cmd_help(void);
void     cmd_idcode(void);
void     set_board_0(void);
void     set_board_1(void);
void     is_shorted(void);
void     cmd_demo(void);

// GPIO Macros
#define TCK_HIGH()   (GPIOC->BSRR = (1U << 0))
#define TCK_LOW()    (GPIOC->BSRR = (1U << (0 + 16)))
#define TMS_HIGH()   (GPIOC->BSRR = (1U << 5))
#define TMS_LOW()    (GPIOC->BSRR = (1U << (5 + 16)))
#define TMS_WRITE(b) do { if(b) TMS_HIGH(); else TMS_LOW(); } while(0)
#define TDI_HIGH()   (GPIOC->BSRR = (1U << 6))
#define TDI_LOW()    (GPIOC->BSRR = (1U << (6 + 16)))
#define TDI_WRITE(b) do { if(b) TDI_HIGH(); else TDI_LOW(); } while(0)
#define TDO_READ()   ((GPIOC->IDR & (1U << 7)) != 0)
#define nRST_HIGH()  (GPIOC->BSRR = (1U << 4))
#define nRST_LOW()   (GPIOC->BSRR = (1U << (4 + 16)))
#define JTRST_HIGH() (GPIOC->BSRR = (1U << 8))
#define JTRST_LOW()  (GPIOC->BSRR = (1U << (8 + 16)))

// Pin definitions from BSDL
#define PB0_CONTROL   159
#define PB0_OUTPUT    158
#define PB0_INPUT     157

// Each STM32F1 has 2 TAPs: DAP + Boundary Scan
#define TAPS_PER_STM32F1    2
#define STM32F1_DAP_IDCODE  0x3BA00477
#define STM32F1_BSR_IDCODE  0x16410041

typedef struct {
    uint32_t dap_idcode;
    uint32_t bsr_idcode;
    uint8_t  dap_tap_index;
    uint8_t  bsr_tap_index;
} STM32F1_Device_t;

// JTAG TAP State Machine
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

// -- extern declarations only (definitions go in lab1.c) --
extern const USART_CMD    commands[];
extern const uint8_t      commands_count;
extern JTAG_State_t       current_tap_state;
extern STM32F1_Device_t   devices[4];
extern uint8_t            num_physical_devices;
extern uint8_t            chain_length;
extern uint32_t           chain_idcodes[8];

#endif /* __MAIN_H */