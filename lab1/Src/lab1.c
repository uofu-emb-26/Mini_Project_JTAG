#include "main.h"
#include "stm32f0xx_hal.h"
#include <assert.h>

void SystemClock_Config(void);

// Define Port C
#define TCK_HIGH()  (GPIOC->BSRR = (1U << 0))
#define TCK_LOW()   (GPIOC->BSRR = (1U << (0 + 16)))

#define TMS_HIGH()  (GPIOC->BSRR = (1U << 1))
#define TMS_LOW()   (GPIOC->BSRR = (1U << (1 + 16)))
#define TMS_WRITE(b) do { if(b) TMS_HIGH(); else TMS_LOW(); } while(0)

#define TDI_HIGH()  (GPIOC->BSRR = (1U << 2))
#define TDI_LOW()   (GPIOC->BSRR = (1U << (2 + 16)))
#define TDI_WRITE(b) do { if(b) TDI_HIGH(); else TDI_LOW(); } while(0)

#define TDO_READ()  ((GPIOC->IDR & (1U << 3)) != 0)

void JTAG_GPIO_Init(void){
    // AHB clock for GPIOC
    RCC->AHBENR |= RCC_AHBENR_GPIOCEN;

    // Clear PC0 to PC4 bits
    GPIOC->MODER &= ~((3U << (0 * 2)) | (3U << (1 * 2)) | (3U << (2 * 2)) | (3U << (3 * 2)) | (3U << (4 * 2)));
    
    // Set PC0(TCK), PC1(TMS), PC2(TDI), PC4(nRST) as General Output (01)
    // PC3(TDO) set to input (00)
    GPIOC->MODER |= ((1U << (0 * 2)) | (1U << (1 * 2)) | (1U << (2 * 2)) | (1U << (4 * 2)));

    // Set PC0, PC1, PC2 push pull (0)
    // Set PC4 (nRST) open drain 
    GPIOC->OTYPER &= ~((1U << 0) | (1U << 1) | (1U << 2)); 
    GPIOC->OTYPER |= (1U << 4);

    // Set OSPEEDR
    // PC0, PC1, PC2 set to high speed (11)
    GPIOC->OSPEEDR |= ((3U << (0 * 2)) | (3U << (1 * 2)) | (3U << (2 * 2)));

    // Set PUPDR
    GPIOC->PUPDR &= ~((3U << (0 * 2)) | (3U << (1 * 2)) | (3U << (2 * 2)) | (3U << (3 * 2)) | (3U << (4 * 2)));
    // PC3(TDO) and PC4(nRST) pull up (01)
    GPIOC->PUPDR |= ((1U << (3 * 2)) | (1U << (4 * 2)));

    // init state (TMS=1, TCK=0, TDI=0, nRST=1 reset)
    GPIOC->BSRR = (1U << 1) | (1U << 4);               // Set
    GPIOC->BSRR = (1U << (0 + 16)) | (1U << (2 + 16)); // Reset
}

void JTAG_Delay(void) {
    // 20 iterations is a safe starting point for a ~1MHz JTAG clock.
    for(volatile uint32_t i = 0; i < 20; i++) {
        __NOP(); 
    }
}

/*
 * Shifts a single bit out to TDI/TMS and reads a bit from TDO.
 * Strictly enforces IEEE 1149.1 Setup and Hold timing requirements.
 */
uint8_t JTAG_Shift_Bit(uint8_t tms_bit, uint8_t tdi_bit){
    uint8_t tdo_bit;

    // FALLING EDGE & SETUP PHASE
    TCK_LOW();                   // Drive clock low
    TMS_WRITE(tms_bit);          // Set Mode Select bit
    TDI_WRITE(tdi_bit);          // Set Data In bit
    
    // SETUP TIME (T_setup): 
    // The data on TDI and TMS must be perfectly stable BEFORE the clock rises.
    JTAG_Delay();                

    // 2. RISING EDGE & HOLD PHASE
    TCK_HIGH();                  // Drive clock high. Target samples TDI/TMS NOW.
    
    // HOLD TIME (T_hold): 
    // Hold TDI/TMS states stable just after the rising edge.
    // This delay also gives the target enough time to stabilize its TDO output.
    JTAG_Delay();                

    // SAMPLE
    // Read the target's output while the clock is safely high.
    tdo_bit = TDO_READ();        
    
    // Return the clock to the low/idle state to complete the cycle.
    TCK_LOW();                   

    return tdo_bit;
}

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void){
  
  HAL_Init();
  SystemClock_Config();
  
  JTAG_GPIO_Init();

  while (1)
  {
    // Send TMS=1, TDI=0
    JTAG_Shift_Bit(1, 0);
        
    // Send TMS=0, TDI=1
    JTAG_Shift_Bit(0, 1);
        
    // Add a tiny delay between pairs to make it easy to spot 
    // the start of a new cycle on the logic analyzer
    for(volatile int i=0; i<100; i++) __NOP();
  }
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
