#include <stdint.h>
#include <stm32f0xx_hal.h>
#include <stm32f0xx_hal_gpio.h>
#include <string.h>
#include "hal_gpio.h"

uint16_t My_HAL_GetPin(uint16_t pin_bits) {
    uint16_t pin;
    if (pin_bits != GPIO_PIN_All) {
        switch (pin_bits) {// 32bit range:
            case (GPIO_PIN_0):
                pin = 0;    // 0-1
                break;
            case (GPIO_PIN_1):
                pin = 1;    // 2-3
                break;
            case (GPIO_PIN_2):
                pin = 2;    // 4-5
                break;
            case (GPIO_PIN_3):
                pin = 3;    // 6-7
                break;
            case (GPIO_PIN_4):
                pin = 4;    // 8-9
                break;
            case (GPIO_PIN_5):
                pin = 5;    // 10-11
                break;
            case (GPIO_PIN_6):
                pin = 6;    // 12-13
                break;
            case (GPIO_PIN_7):
                pin = 7;    // 14-15
                break;
            case (GPIO_PIN_8):
                pin = 8;    // 16-17
                break;
            case (GPIO_PIN_9):
                pin = 9;    // 18-19
                break;
            case (GPIO_PIN_10):
                pin = 10;   // 20-21
                break;
            case (GPIO_PIN_11):
                pin = 11;   // etc
                break;
            case (GPIO_PIN_12):
                pin = 12;
                break;
            case (GPIO_PIN_13):
                pin = 13;
                break;
            case (GPIO_PIN_14):
                pin = 14;
                break;
            case (GPIO_PIN_15):
                pin = 15;   // 30-31
                break;
        }
    }
    else pin = 16;

    return pin;
}

void My_HAL_GPIO_Init(GPIO_TypeDef  *GPIOx, GPIO_InitTypeDef *GPIO_Init)
{
    uint16_t pin = My_HAL_GetPin(GPIO_Init->Pin);
    uint16_t pin_offset = pin * 2;

    // Alternate Functions
    if ((GPIO_Init->Mode == GPIO_MODE_AF_PP) || (GPIO_Init->Mode == GPIO_MODE_AF_OD)) {
        // Set mode to AF
        GPIOx->MODER &= ~(0b11 << pin_offset);
        GPIOx->MODER |=  (0b10 << pin_offset);
    
        // Set AFR
        uint32_t afr_index = (pin < 8) ? 0 : 1;
        uint32_t afr_shift = (pin % 8) * 4;
    
        GPIOx->AFR[afr_index] &= ~(0b1111 << afr_shift);
        GPIOx->AFR[afr_index] |=  (GPIO_Init->Alternate << afr_shift);
    }
    
    // I/O Mode
    switch (GPIO_Init->Mode) {
        // 00 Input
        case (GPIO_MODE_INPUT):
            GPIOx->MODER &= ~(0b11 << pin_offset);
            break;
        // 01 General-purpose Output
        case (GPIO_MODE_OUTPUT_PP):
            GPIOx->MODER &= ~(0b11 << pin_offset);
            GPIOx->MODER |=  (0b01 << pin_offset);
            break;
        // 10 Alternate Function
        case (GPIO_MODE_AF_PP):
        case (GPIO_MODE_AF_OD):
            /* AF implemented above
            GPIOx->MODER &= ~(0b11 << pin_offset);
            GPIOx->MODER |=  (0b10 << pin_offset); */
            break;
        // 11 Analog
        case (GPIO_MODE_ANALOG):
            GPIOx->MODER |=  (0b11 << pin_offset);
            break;
    }

    // I/O Push-Pull Output Type
    if (GPIO_Init->Mode == GPIO_MODE_AF_OD) {
        GPIOx->OTYPER |=  (0b1 << pin);   // Open-Drain
    } else {
        GPIOx->OTYPER &= ~(0b1 << pin);   // Push-Pull
    }

    // I/O Pull-Up/Down
    switch (GPIO_Init->Pull) {
        // 00: No Pull-Up/Down
        case (GPIO_NOPULL):
            GPIOx->PUPDR &= ~(0b11 << pin_offset);
            break;
        // 01: Pull-Up
        case (GPIO_PULLUP):
            GPIOx->PUPDR &= ~(0b11 << pin_offset);
            GPIOx->PUPDR |=  (0b01 << pin_offset);
            break;
        // 10: Pull-Down
        case (GPIO_PULLDOWN):
            GPIOx->PUPDR &= ~(0b11 << pin_offset);
            GPIOx->PUPDR |=  (0b10 << pin_offset);
            break;
        // 11: Reserved
    }

    // I/O Output Speed
    switch (GPIO_Init->Speed) {
        // x0 Low speed
        case (GPIO_SPEED_LOW):
            GPIOx->OSPEEDR &= ~(0b11 << pin_offset);
            break;
        // 01 Medium speed
        case (GPIO_SPEED_MEDIUM):
            GPIOx->OSPEEDR &= ~(0b11 << pin_offset);
            GPIOx->OSPEEDR |=  (0b01 << pin_offset);
            break;
        // 11 High speed
        case (GPIO_SPEED_HIGH):
            GPIOx->OSPEEDR |= (0b11 << pin_offset);
            break;
    }
}

void My_HAL_GPIO_InitLEDs() {
    GPIO_InitTypeDef initRed = {GPIO_PIN_6,
        GPIO_MODE_OUTPUT_PP,
        GPIO_NOPULL,
        GPIO_SPEED_FREQ_LOW
      };
      GPIO_InitTypeDef initBlue = {GPIO_PIN_7,
        GPIO_MODE_OUTPUT_PP,
        GPIO_NOPULL,
        GPIO_SPEED_FREQ_LOW
      };
      GPIO_InitTypeDef initOrange = {GPIO_PIN_8,
        GPIO_MODE_OUTPUT_PP,
        GPIO_NOPULL,
        GPIO_SPEED_FREQ_LOW
      };
      GPIO_InitTypeDef initGreen = {GPIO_PIN_9,
        GPIO_MODE_OUTPUT_PP,
        GPIO_NOPULL,
        GPIO_SPEED_FREQ_LOW
      };

    My_HAL_GPIO_Init(GPIOC, &initRed);
    My_HAL_GPIO_Init(GPIOC, &initBlue);
    My_HAL_GPIO_Init(GPIOC, &initOrange);
    My_HAL_GPIO_Init(GPIOC, &initGreen);
}

void My_HAL_GPIO_InitUserBtn() {
    GPIO_InitTypeDef initButton = {
        GPIO_PIN_0,
        GPIO_MODE_INPUT,
        GPIO_PULLDOWN,
        GPIO_SPEED_FREQ_LOW,
    };

    My_HAL_GPIO_Init(GPIOA, &initButton);
}

/*
void My_HAL_GPIO_DeInit(GPIO_TypeDef  *GPIOx, uint32_t GPIO_Pin)
{
}
*/

/*
GPIO_PinState My_HAL_GPIO_ReadPin(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin)
{
    return -1;
}
*/

/*
void My_HAL_GPIO_WritePin(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin, GPIO_PinState PinState)
{
}
*/

/*
void My_HAL_GPIO_TogglePin(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin)
{
}
*/

// Configures a line as an interrupt source as per periphman p219.
void My_HAL_GPIO_EXTI_Enable(uint16_t EXTI_Line)
{
    // Enable (unmask) interrupt generation
    EXTI->IMR |= (0b1 << EXTI_Line);
    // Set rising-edge trigger
    if ((EXTI_Line != 18) && ((EXTI_Line < 23) || (EXTI_Line == 31))) {
        EXTI->RTSR |= (0b1 << EXTI_Line);
        // falling edge trigger: EXTI->FTSR |= (0b1 << EXTI_Line);
    }
}

// Sets up TIM2 with update event triggering interrupt at set period
void My_HAL_TIM2_Init()
{
    // Enable timer 2 (TIM2) in RCC
    // Peripheral ref, page 125
    RCC->APB1ENR |= 0b1;

    // Configure timer to trigger UEV at 4 Hz
    // Peripheral ref, page 406
    TIM2->PSC = 7999;
    TIM2->ARR = 250;

    // Configure timer to generate interrupt on UEV
    // Peripheral ref, page 452
    TIM2->DIER |= TIM_DIER_UIE;

    // Enable/start timer
    // Peripheral ref, page 446
    TIM2->CR1 |= 0b1;

    // Enable timer handler in NVIC
    // Peripheral ref, page 947 for example code
    NVIC_EnableIRQ(TIM2_IRQn);
}

void My_HAL_TIM3_Init()
{
    // Enable TIM3 in RCC
    // Peripheral ref, page 125
    RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;

    // Configure UEV period
    uint16_t arr_val = 20;
    TIM3->PSC = 499;
    TIM3->ARR = arr_val;

    // Use CCMR1 to config output to PWM
    // Periph ref p456

    // CC1S: 00 Output, bits 0:1
    TIM3->CCMR1 &= ~(0b11);
    // CC2S: 00 Output, bits 9:8
    TIM3->CCMR1 &= ~(0b11 << 8);

    // OC1M: 111 PWM2, bits 6:4
    TIM3->CCMR1 |=  (0b111 << 4);
    // OC2M: 110 PWM1, bits 14:12
    TIM3->CCMR1 &= ~(0b111 << 12);
    TIM3->CCMR1 |=  (0b110 << 12);

    // OC1PE: 1 Output compare preload, bit 3
    TIM3->CCMR1 |=  (0b1 << 3);
    // OC2PE: 1 Output compare preload, bit 11
    TIM3->CCMR1 |=  (0b1 << 11);

    // Set output enable in CCER
    // PR p460
    TIM3->CCER |=  0b1;         // Enable ch 1
    TIM3->CCER |= (0b1 << 4);   // Enable ch 2

    // Set capture/compare to 20% of ARR
    uint16_t arr_val_20p = arr_val / 5;
    TIM3->CCR1 = arr_val_20p; // Channel 1
    TIM3->CCR2 = arr_val_20p; // Channel 2

    // Enable
    TIM3->CR1 |= 0b1;
}

void My_HAL_USART_Init()
{
    // Set the Baud rate for communication to be 115200 bits/second.
    // BRR = f_clk / baud rate
    USART3->BRR = HAL_RCC_GetHCLKFreq() / 115200;

    // Other settings
    /* USART3->CR1 &= ~(USART_CR1_M);    // 8-bit
    USART3->CR1 &= ~(USART_CR1_PCE);  // No parity */

    // Enable the transmitter and receiver hardware.
    USART3->CR1 |= (0b1 << 3); // Transmitter enable
    USART3->CR1 |= (0b1 << 2); // Receiver enable

    // Peripheral enable/disable bit in control register
    USART3->CR1 |= 0b1; // USART enable, p747
}

void My_HAL_USART_Print_Char(char input)
{
    // Check USART flag indicating transmit register is empty
    while ((USART3->ISR & USART_ISR_TXE) == 0) { }

    // Write character into transmit data register
    USART3->TDR = input;
}

void My_HAL_USART_Print_String(const char *input)
{
    while (*input) {
        My_HAL_USART_Print_Char(*input++);
    }
}

void My_HAL_I2C_Init()
{
    // Set parameters in TIMINGR register
    // 100 kHz standard-mode I2C
    I2C2->TIMINGR &= ~(0b1111   << I2C_TIMINGR_PRESC_Pos);
    I2C2->TIMINGR |=  (0b0001   << I2C_TIMINGR_PRESC_Pos);

    I2C2->TIMINGR &= ~(0b1111   << I2C_TIMINGR_SCLDEL_Pos);
    I2C2->TIMINGR |=  (0x4      << I2C_TIMINGR_SCLDEL_Pos);

    I2C2->TIMINGR &= ~(0b1111   << I2C_TIMINGR_SDADEL_Pos);
    I2C2->TIMINGR |=  (0x2      << I2C_TIMINGR_SDADEL_Pos);
    
    I2C2->TIMINGR &= ~(0xFF     << I2C_TIMINGR_SCLH_Pos);
    I2C2->TIMINGR |=  (0x0F     << I2C_TIMINGR_SCLH_Pos);

    I2C2->TIMINGR &= ~(0xFF     << I2C_TIMINGR_SCLL_Pos);
    I2C2->TIMINGR |=  (0x13     << I2C_TIMINGR_SCLL_Pos);

    // Enable
    I2C2->CR1 |= 0b1;
}

void I2C_Start()
{
    // Set slave address
    // Set NBYTES
}

void I2C_Write()
{
    // Set write
    // START
    // While nBYTES > 0
        // Wait for TXIS or NACKF
            // NACKF: Error LED
        // Write next data byte in TXDR
    // Wait for TC
}

void I2C_Read()
{
    
    // Set read
    // START
    // While nBYTES > 0
        // Wait for RXNE or NACKF
            // NACKF: Error LED
        // Read next data byte in RXDR
    // Wait for TC
}

void I2C_Transaction()
{
    // Start
    // Read, write, etc
    // write dest
    // . The 7 LSb represent the actual register address while the MSb enables address auto-increment.
    // when writing hex 0x28 
    // multi-byte 0x28 | (0b1 << 7)
    // write payload

    // DON'T Stop, since we aren't using anything else and it can break things
}

void My_HAL_I2C_Transaction()
{
    I2C2->CR2 &= ~( (0xFF << 16) | (0x3FF << 0) ); // Clear SADD and NBYTES
    // Set transaction parameters for write
    I2C2->CR2 |=  (0x69 << 1);    // SADD Slave Address 0x69

    I2C2->CR2 |=  (0b1  << 16); // NBYTES Transmit 1 byte

    I2C2->CR2 &= ~(0b1 << 10); // RD_WRN Write
    I2C2->CR2 |=  (0b1 << 13); // START On

    // Wait until either TXIS or NACKF are set
    while(
        ((I2C2->ISR & I2C_ISR_TXIS_Msk)  == 0)
        &&
        ((I2C2->ISR & I2C_ISR_NACKF_Msk) == 0)
    )
    {
        if (I2C2->ISR & I2C_ISR_NACKF_Msk) {
            HAL_GPIO_WritePin(GPIOC, PIN_RED, 1);
            HAL_GPIO_WritePin(GPIOC, PIN_BLUE, 1);
        }
    }

    I2C2->TXDR = 0x0F;       // TXDR holds address of WHO_AM_I

    // Wait until TC is set
    while(!(I2C2->ISR & I2C_ISR_TC_Msk)) { }

    // Set transaction parameters for read
    I2C2->CR2 &= ~(0b1111111111); // SADD Clear
    I2C2->CR2 |=  (0x69 << 1);    // SADD Slave Address 0x69

    I2C2->CR2 &= ~(0b1111111    << 16); // NBYTES Clear
    I2C2->CR2 |=  (0b1          << 16); // NBYTES Transmit 1 byte

    I2C2->CR2 |=  (0b1 << 10); // RD_WRN Read
    I2C2->CR2 |=  (0b1 << 13); // START On

    // Wait until either RXNE or NACKF are set
    while(
        !(I2C2->ISR & I2C_ISR_RXNE_Msk)
        &&
        !(I2C2->ISR & I2C_ISR_NACKF_Msk)
    )
    {
        if (I2C2->ISR & I2C_ISR_NACKF_Msk) {
            HAL_GPIO_WritePin(GPIOC, PIN_RED, 1);
            HAL_GPIO_WritePin(GPIOC, PIN_ORANGE, 1);
        }
    }

    // Wait until TC
    while(!(I2C2->ISR & I2C_ISR_TC_Msk)) { }

    // Check RXDR = Slave Address
    if (I2C2->RXDR == 0xD3) {
        HAL_GPIO_WritePin(GPIOC, PIN_GREEN,  1);
    }
    else {
        HAL_GPIO_WritePin(GPIOC, PIN_RED, 1);
    }

    I2C2->CR2 |= (0b1 << 14); // STOP On
}