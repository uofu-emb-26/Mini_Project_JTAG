#include "main.h"
#include "stm32f0xx_hal.h"

// PC0: TCK, PC1: TMS, PC2: TDI, PC3: TDO, PC4: nRST
#define TCK_HIGH()  (GPIOC->BSRR = (1U << 0))
#define TCK_LOW()   (GPIOC->BSRR = (1U << (0 + 16)))

#define TMS_HIGH()  (GPIOC->BSRR = (1U << 5))
#define TMS_LOW()   (GPIOC->BSRR = (1U << (5 + 16)))
#define TMS_WRITE(b) do { if(b) TMS_HIGH(); else TMS_LOW(); } while(0)

#define TDI_HIGH()  (GPIOC->BSRR = (1U << 6))
#define TDI_LOW()   (GPIOC->BSRR = (1U << (6 + 16)))
#define TDI_WRITE(b) do { if(b) TDI_HIGH(); else TDI_LOW(); } while(0)

#define TDO_READ()  ((GPIOC->IDR & (1U << 3)) != 0)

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

// Function Declaration
void SystemClock_Config(void);
void JTAG_GPIO_Init(void);
void JTAG_Delay(void);
uint8_t JTAG_Shift_Bit(uint8_t tms_bit, uint8_t tdi_bit);
uint32_t JTAG_Read_IDCODE(void);

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void){
  
  HAL_Init();
  SystemClock_Config();

  JTAG_GPIO_Init();
  HAL_Delay(1000);

  while (1)
  {
    volatile uint32_t target_idcode = JTAG_Read_IDCODE();

    // Add a long delay to easily capture one full read on the logic analyzer
    HAL_Delay(1000);
  }
}

// JTAG Delay Function, 20 is enough for 1MHz
void JTAG_Delay(void){
    for(volatile uint32_t i = 0; i < 20; i++) {
        __NOP(); 
    }
}

// JTAG GPIO Init
void JTAG_GPIO_Init(void) {
    // Enable RCC Clock for GPIOC
    RCC->AHBENR |= RCC_AHBENR_GPIOCEN;

    // Clear MODER bits for PC0, PC3, PC4, PC5, and PC6
    GPIOC->MODER &= ~((3U << (0 * 2)) | (3U << (3 * 2)) | (3U << (4 * 2)) | (3U << (5 * 2)) | (3U << (6 * 2)));
    
    // PC0(TCK), PC5(TMS), PC6(TDI), PC4(nRST) Set to General Output (01)
    // PC3(TDO) remains Input (00)
    GPIOC->MODER |= ((1U << (0 * 2)) | (1U << (5 * 2)) | (1U << (6 * 2)) | (1U << (4 * 2)));

    // OTYPER
    // PC0, PC5, PC6 Push-Pull (Reset state)
    // PC4 (nRST) Open-drain (Protect board)
    GPIOC->OTYPER &= ~((1U << 0) | (1U << 5) | (1U << 6)); 
    GPIOC->OTYPER |= (1U << 4);

    // OSPEEDR
    // PC0, PC5, PC6 Set to High-speed (11)
    GPIOC->OSPEEDR |= ((3U << (0 * 2)) | (3U << (5 * 2)) | (3U << (6 * 2)));

    // PUPDR
    // Clear pull-up/down resistors for the pins we are using
    GPIOC->PUPDR &= ~((3U << (0 * 2)) | (3U << (3 * 2)) | (3U << (4 * 2)) | (3U << (5 * 2)) | (3U << (6 * 2)));
    // PC3(TDO) and PC4(nRST) Set to pull-up (01)
    GPIOC->PUPDR |= ((1U << (3 * 2)) | (1U << (4 * 2)));

    // Init state: TMS=1, TCK=0, TDI=0, nRST=1
    // Note: TMS is now bit 5, TDI is now bit 6
    GPIOC->BSRR = (1U << 5) | (1U << 4);               // Set PC5(TMS) and PC4(nRST) High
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

uint32_t JTAG_Read_IDCODE(void) {
    uint32_t idcode = 0;

    // Reset the TAP and go to Idle
    JTAG_Reset_TAP();

    // Navigate from Idle to Shift-DR
    JTAG_Shift_Bit(1, 0); // Idle -> Select-DR-Scan
    JTAG_Shift_Bit(0, 0); // Select-DR-Scan -> Capture-DR
    JTAG_Shift_Bit(0, 0); // Capture-DR -> Shift-DR
    current_tap_state = TAP_SHIFT_DR;

    // Shift out the 32-bit IDCODE (LSB first)
    for (int i = 0; i < 32; i++) {
        // CRITICAL: Must set TMS=1 to exit Shift-DR.
        uint8_t tms = (i == 31) ? 1 : 0; 
        
        uint8_t tdo = JTAG_Shift_Bit(tms, 0); 
        
        if (tdo) {
            idcode |= (1U << i); // Reassemble the bits into a 32-bit integer
        }
    }
    
    // Now in Exit1-DR. Navigate back to Idle safely.
    current_tap_state = TAP_EXIT1_DR;
    JTAG_Shift_Bit(1, 0); // Exit1-DR -> Update-DR
    JTAG_Shift_Bit(0, 0); // Update-DR -> Idle
    current_tap_state = TAP_RUN_TEST_IDLE;

    return idcode;
}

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
