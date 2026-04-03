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
    GPIO_TypeDef *port;
    uint16_t pin;
    uint8_t alt_fn;
} USART_PIN;

static const USART_PIN TX_PB10 = {GPIOB, GPIO_PIN_10, GPIO_AF4_USART3};
static const USART_PIN TX_PC4  = {GPIOC, GPIO_PIN_4,  GPIO_AF1_USART3};
static const USART_PIN TX_PC10 = {GPIOC, GPIO_PIN_10, GPIO_AF1_USART3};
static const USART_PIN TX_PD8  = {GPIOD, GPIO_PIN_8,  GPIO_AF0_USART3};

static const USART_PIN RX_PB11 = {GPIOB, GPIO_PIN_11, GPIO_AF4_USART3};
static const USART_PIN RX_PC4  = {GPIOC, GPIO_PIN_5,  GPIO_AF1_USART3};
static const USART_PIN RX_PC10 = {GPIOC, GPIO_PIN_11, GPIO_AF1_USART3};
static const USART_PIN RX_PD8  = {GPIOD, GPIO_PIN_9,  GPIO_AF0_USART3};

void        USART_Init(USART_PIN pin_tx, USART_PIN pin_rx);
void        USART_Tick(uint16_t *key_count, char *input);
void        USART_Execute(char *input);
void        USART_Print_Char(char input);
void        USART_Print_String(const char *input);
void        USART_Prompt(void);

#endif