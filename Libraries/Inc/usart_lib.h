#include <stdint.h>
#include <stm32f0xx_hal.h>
#include <stm32f0xx_hal_gpio.h>

#ifndef USART_LIB_H
#define USART_LIB_H

#include "stm32f0xx_hal.h"

/*
 * Combination of GPIO port, pin, and alternate function.
 * Use only the constant combinations declared below.
 */
typedef struct {
    GPIO_TypeDef    *port;
    uint16_t        tx;
    uint16_t        rx;
    uint8_t         alt_fn;
} USART_PAIR;

static const USART_PAIR PB10_PB11 = {GPIOB, GPIO_PIN_10, GPIO_PIN_11, GPIO_AF4_USART3};
static const USART_PAIR PC4_PC5   = {GPIOC, GPIO_PIN_4,  GPIO_PIN_5,  GPIO_AF1_USART3};
static const USART_PAIR PC10_PC11 = {GPIOC, GPIO_PIN_10, GPIO_PIN_11, GPIO_AF1_USART3};
static const USART_PAIR PD8_PD9   = {GPIOD, GPIO_PIN_8,  GPIO_PIN_9,  GPIO_AF0_USART3};

void        USART_Init(USART_PAIR pair, uint32_t baud_rate);
void        USART_Tick(uint16_t *key_count, char *input);
void        USART_Execute(char *input);
void        USART_printc(char input);
void        USART_printstr(const char *input);
void        USART_println(const char *input);
void        USART_Prompt(void);

#endif