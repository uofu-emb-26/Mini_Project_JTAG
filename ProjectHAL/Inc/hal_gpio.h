#include <stdint.h>
#include <stm32f0xx_hal.h>
#include <stm32f0xx_hal_gpio.h>

#ifndef HAL_GPIO_H
#define HAL_GPIO_H

#include "stm32f0xx_hal.h"

#define PIN_RED     GPIO_PIN_6
#define PIN_BLUE    GPIO_PIN_7
#define PIN_ORANGE  GPIO_PIN_8
#define PIN_GREEN   GPIO_PIN_9

#endif

uint16_t        My_HAL_GetPin(uint16_t pin_bits);
void            My_HAL_GPIO_Init(GPIO_TypeDef  *GPIOx, GPIO_InitTypeDef *GPIO_Init);
void            My_HAL_GPIO_DeInit(GPIO_TypeDef  *GPIOx, uint32_t GPIO_Pin);
GPIO_PinState   My_HAL_GPIO_ReadPin(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin);
void            My_HAL_GPIO_WritePin(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin, GPIO_PinState PinState);
void            My_HAL_GPIO_TogglePin(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin);
void            My_HAL_GPIO_InitLEDs(void);
void            My_HAL_GPIO_InitUserBtn(void);
void            My_HAL_GPIO_EXTI_Enable(uint16_t EXTI_Line);
void            My_HAL_TIM2_Init(void);
void            My_HAL_TIM3_Init(void);
void            My_HAL_Dim_LEDs(void);
void            My_HAL_USART_Init(void);
void            My_HAL_USART_Print_Char(char input);
void            My_HAL_USART_Print_String(const char *input);
void            My_HAL_I2C_Init(void);
void            My_HAL_I2C_Transaction(void);