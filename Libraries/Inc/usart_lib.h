#include <stdint.h>
#include <stm32f0xx_hal.h>
#include <stm32f0xx_hal_gpio.h>

#ifndef USART_LIB_H
#define USART_LIB_H

#include "stm32f0xx_hal.h"

void        USART_Init(void);
void        USART_Tick(uint16_t *key_count, char *input);
void        USART_Execute(char *input);
void        USART_Print_Char(char input);
void        USART_Print_String(const char *input);
void        USART_Prompt(void);

#endif