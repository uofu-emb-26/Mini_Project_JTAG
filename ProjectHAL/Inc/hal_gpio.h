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

uint16_t    GetPin(uint16_t pin_bits);
void        InitGPIO(GPIO_TypeDef  *GPIOx, GPIO_InitTypeDef *GPIO_Init);
void        InitLEDs(void);
void        InitUSART(void);
void        RunUSART(uint16_t *key_count, char *input);
void        TickUSART(uint16_t *key_count, char *input);
void        My_HAL_USART_Init(void);
void        My_HAL_USART_Print_Char(char input);
void        My_HAL_USART_Print_String(const char *input);