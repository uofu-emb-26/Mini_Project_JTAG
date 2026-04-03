#include <stdint.h>
#include <stm32f0xx_hal.h>
#include <stm32f0xx_hal_gpio.h>
#include <string.h>
#include <assert.h>
#include "usart_lib.h"
#include "gpio_lib.h"

/*
 * Configures and enables USART peripheral on the specified pins.
 * Currently only supports USART3 pins: PC4/5, PB10/11, PD8/9, PC10/11.
 * 
 * Parameters:
 * - pin_tx  : GPIO port, pin number, and alternate function for TX.
 * - pin_rx  : GPIO port, pin number, and alternate function for RX.
 */
void USART_Init(USART_PIN pin_tx, USART_PIN pin_rx) {

    __HAL_RCC_USART3_CLK_ENABLE();
    
    GPIO_InitTypeDef initTX = {pin_tx.pin,
        GPIO_MODE_AF_PP,
        GPIO_PULLUP,
        GPIO_SPEED_FREQ_LOW,
        pin_tx.alt_fn
    };
    
    GPIO_InitTypeDef initRX = {pin_rx.pin,
        GPIO_MODE_AF_PP,
        GPIO_PULLUP,
        GPIO_SPEED_FREQ_LOW,
        pin_rx.alt_fn
    };
    
    InitGPIO(pin_tx.port, &initTX);
    InitGPIO(pin_rx.port, &initRX);

    // Set Baud rate to 115200
    // BRR = f_clk / baud rate
    USART3->BRR = HAL_RCC_GetHCLKFreq() / 115200;

    USART3->CR1 |= (0b1 << 3); // Transmitter enable
    USART3->CR1 |= (0b1 << 2); // Receiver enable
    USART3->CR1 |= (0b1 << 5); // RX interrupt enable (USART)
    USART3->CR1 |=  0b1;       // USART enable, p747

    NVIC_EnableIRQ(USART3_4_IRQn);
    NVIC_SetPriority(USART3_4_IRQn, 1); // RX interrupt enable (NVIC)

    USART_Print_String("\r\nUSART connection established.");
    USART_Prompt();
}

/*
    Processes USART input, validates it, and executes a command if possible.
*/
void USART_Tick(uint16_t *key_count, char *input) {

    // If new character is received
    if ((USART3->ISR & USART_ISR_RXNE) != 0) {

        // Read character from register and store it
        input[*key_count] = USART3->RDR;

        USART_Print_Char(input[*key_count]);

        // End of command
        if (input[*key_count] == '\r') {
            input[*key_count] = '\0';
            *key_count = 0;
            USART_Execute(input);
        }
        else (*key_count)++;
    }
}

/*
    Given a complete line of input, executes command or reports invalid.
*/
void USART_Execute(char *input)
{
    if (strcmp(input, "signal") == 0) {
        USART_Print_String("\r\nSending signal!");
        USART_Print_String("\r\n...");
        USART_Print_String("\r\nDone!");
    }
    else {
        USART_Print_String("\r\nInvalid command: ");
        USART_Print_String(input);
    }
    USART_Prompt();
}

/*
    Prints a single character to terminal.
*/
void USART_Print_Char(char input)
{
    // Check USART flag indicating transmit register is empty
    while ((USART3->ISR & USART_ISR_TXE) == 0) { }

    // Write character into transmit data register
    USART3->TDR = input;
}

/*
    Prints a string to terminal.
*/
void USART_Print_String(const char *input)
{
    while (*input) {
        USART_Print_Char(*input++);
    }
}

/*
    Prompts user for input.
*/
void USART_Prompt() {
    USART_Print_String("\r\n>| ");
}