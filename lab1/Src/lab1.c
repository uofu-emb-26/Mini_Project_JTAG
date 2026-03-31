#include "main.h"
#include "stm32f0xx_hal.h"
#include <assert.h>
#include "hal_gpio.h"


void SystemClock_Config(void);

void jtagDelay(void)
{
  for(uint8_t i = 0; i < 21; i++)
  {
  }
}



uint8_t shiftBit(uint8_t tms, uint8_t tdi)
{
  // assumption: called on rising edge of timer.
  // TMS is GPIO_PIN_1
  // TDI is GPIO_PIN_2
  // TDO is GPIO_PIN_3

  jtagDelay();

  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_1, tms ? GPIO_PIN_SET : GPIO_PIN_RESET);
  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_2, tdi ? GPIO_PIN_SET : GPIO_PIN_RESET);

  jtagDelay();

  uint16_t tdoBitValue = 0;

  return (tdoBitValue == GPIO_PIN_SET) ? 1 : 0;
}

void TIM2_1MHz_Init(void)
{
    // Enable clock for TIM2
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;

    // Prescaler = 0 → 8 MHz
    TIM2->PSC = 0;

    // Auto-reload = 3
    TIM2->ARR = 10;

    // Toggle mode on CH1
    TIM2->CCMR1 &= ~(7 << 4);
    TIM2->CCMR1 |= (3 << 4); // Toggle mode

    // Enable output compare
    TIM2->CCER |= TIM_CCER_CC1E;

    // Set compare value
    TIM2->CCR1 = 0;

    // Enable timer
    TIM2->CR1 |= TIM_CR1_CEN;
}

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  HAL_Init(); // Reset of all peripherals, init the Flash and Systick

  SystemClock_Config(); //Configure the system clock

  HAL_RCC_GPIOC_CLK_Enable();
  __HAL_RCC_USART3_CLK_ENABLE();

  // see page 2 of project proposal
  // IC             Controller
  // PC0  -- TCK --> PA14
  // PC1  -- TMS --> PA13
  // PC2  -- TDI --> PA15
  // PC3 <-- TDO -- PB3

  GPIO_InitTypeDef initTCK = {GPIO_PIN_0,
                              GPIO_MODE_OUTPUT_PP,
                              GPIO_SPEED_FREQ_LOW,
                              GPIO_PULLUP};

  GPIO_InitTypeDef initTMS = {GPIO_PIN_1,
                              GPIO_MODE_OUTPUT_PP,
                              GPIO_SPEED_FREQ_LOW,
                              GPIO_PULLUP};

  GPIO_InitTypeDef initTDI = {GPIO_PIN_2,
                              GPIO_MODE_OUTPUT_PP,
                              GPIO_SPEED_FREQ_LOW,
                              GPIO_PULLUP};

  GPIO_InitTypeDef initTDO = {GPIO_PIN_3,
                              GPIO_MODE_INPUT,
                              GPIO_SPEED_FREQ_LOW,
                              GPIO_NOPULL};

  GPIO_InitTypeDef GPIO_InitStruct = {GPIO_PIN_0,
                              GPIO_MODE_AF_PP,
                              GPIO_SPEED_FREQ_HIGH,
                              GPIO_NOPULL,
                              GPIO_AF2_TIM2};


  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
                              
  HAL_GPIO_Init(GPIOC, &initTCK);
  HAL_GPIO_Init(GPIOC, &initTMS);
  HAL_GPIO_Init(GPIOC, &initTDI);
  HAL_GPIO_Init(GPIOC, &initTDO);

  TIM2_1MHz_Init();
  USART_Init();
  InitLEDs();

  while (1)
  {
    //HAL_GPIO_WritePin(GPIOC, GPIO_PIN_0, GPIO_PIN_SET);
    shiftBit(0, 0);
    shiftBit(0, 1);
    shiftBit(1, 0);
    shiftBit(1, 1);
  }
}

// void tckClockSetup()
// {
//   // Enable TIM2 clock in RCC
//   RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;

//   // Set Prescaler and Auto-Reload
//   TIM2->PSC = 0;
//   TIM2->ARR = 3;
//   //1 Mhz

//  // Toggle mode on CH1
//     TIM2->CCMR1 &= ~(7 << 4);
//     TIM2->CCMR1 |= (3 << 4); // Toggle mode

//     // Enable output compare
//     TIM2->CCER |= TIM_CCER_CC1E;

//     // Set compare value
//     TIM2->CCR1 = 0;

//     // Enable timer
//     TIM2->CR1 |= TIM_CR1_CEN;
//   NVIC_EnableIRQ(TIM2_IRQn);
// }

// void TIM2_IRQHandler(void) {
//     if (TIM2->SR & TIM_SR_UIF) { // Check update interrupt flag
//         TIM2->SR &= ~TIM_SR_UIF; // Clear pending flag

//         HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_0);
//     }
// }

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
