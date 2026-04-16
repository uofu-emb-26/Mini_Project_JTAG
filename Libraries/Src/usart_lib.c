#include <stdint.h>
#include <stm32f0xx_hal.h>
#include <stm32f0xx_hal_gpio.h>
#include <string.h>
#include <assert.h>
#include <stdio.h>
#include <stdarg.h>
#include "usart_lib.h"
#include "gpio_lib.h"

/*
 * Configures and enables USART peripheral on the specified pins.
 * Currently only supports USART3 pins: PC4/5, PB10/11, PD8/9, PC10/11.
 * 
 * Parameters:
 * - pair     : GPIO port, pin number, and alternate function for TX + RX.
 * - baud_rate: Desired baud rate. This should generally be 115200.
 */
void USART_Init(USART_PAIR pair, uint32_t baud_rate) {

    __HAL_RCC_USART3_CLK_ENABLE();
    
    GPIO_InitTypeDef initTX = {pair.tx,
        GPIO_MODE_AF_PP,
        GPIO_PULLUP,
        GPIO_SPEED_FREQ_LOW,
        pair.alt_fn
    };
    
    GPIO_InitTypeDef initRX = {pair.rx,
        GPIO_MODE_AF_PP,
        GPIO_PULLUP,
        GPIO_SPEED_FREQ_LOW,
        pair.alt_fn
    };
    
    InitGPIO(pair.port, &initTX);
    InitGPIO(pair.port, &initRX);

    // BRR = f_clk / baud rate
    USART3->BRR = HAL_RCC_GetHCLKFreq() / baud_rate;

    USART3->CR1 |= (0b1 << 3); // Transmitter enable
    USART3->CR1 |= (0b1 << 2); // Receiver enable
    USART3->CR1 |= (0b1 << 5); // RX interrupt enable (USART)
    USART3->CR1 |=  0b1;       // USART enable, p747

    NVIC_EnableIRQ(USART3_4_IRQn);
    NVIC_SetPriority(USART3_4_IRQn, 1); // RX interrupt enable (NVIC)

    USART_printf("USART connection established.");
    USART_Prompt();
}

/*
 * Prints the provided character to terminal.
 */
void USART_printc(char input)
{
    // Check USART flag indicating transmit register is empty
    while ((USART3->ISR & USART_ISR_TXE) == 0) { }

    // Write character into transmit data register
    USART3->TDR = input;
}

/*
 * Prints the provided string to terminal.
 */
void USART_printstr(const char *input)
{
    while (*input) {
        USART_printc(*input++);
    }
}

/*
 * Prints the provided string to terminal on a new line.
 */
void USART_println(const char *input) {
    USART_printstr("\r\n");
    USART_printstr(input);
}

/*
 * Prints formatted string to terminal. 

 * Parameters:
 * - format  : Literal text and format specifiers.
 * - ...     : Data to fill format specifiers.
 */
void USART_printf(const char *format, ...) {
    va_list args;
    char output[256];

    va_start(args, format);
    vsnprintf(output, sizeof(output), format, args);
    va_end(args);

    USART_println(output);
}

/*
 * Prompts the user for input with a terminal label.
 */
void USART_Prompt() {
    USART_printf(">| ");
}

/*
 * Processes USART input, validates it, and executes it as a command if line ends.
 */
void USART_Tick(uint16_t *key_count, char *input) {

    // If new character is received
    if ((USART3->ISR & USART_ISR_RXNE) != 0) {

        // Read character from register and store it
        char new_char = USART3 -> RDR;

        // Backspace case
        if (new_char == 0x7f) {
            if ((*key_count) > 0) { // Ignore backspace at prompt start
                // Remove last char from string
                input[*key_count] = '\0';
                (*key_count)--;
                
                // Remove last char from terminal
                USART_printstr("\b \b");
            }
        }
        else {
            input[*key_count] = new_char;
            USART_printc(new_char);

            // Check for end of command
            if (new_char == '\r') {
                input[*key_count] = '\0'; // Add terminator
                *key_count = 0;
                USART_Execute(input);
            }
            else (*key_count)++;
        }
    }
}

static const USART_CMD *cmd_list = NULL;
static uint16_t cmd_count = 0;

/*
 * Processes and attempts to execute terminal commands.
 */
void USART_Execute(char *input)
{
    for (uint16_t i = 0; i < cmd_count; i++) {
        if (strcmp(input, cmd_list[i].name) == 0) { // Valid command
            cmd_list[i].function();
            USART_Prompt();
            return;
        }
    }

    USART_printf("Invalid command: %s", input);
    USART_Prompt();
}

/*
 * Binds terminal command strings to functions.
 */
void USART_CMD_REG(const USART_CMD *cmds, uint16_t count) {
    cmd_list  = cmds;
    cmd_count = count;
}

void USART_CMD_HELP() {
    USART_printf("Command - Description");
    USART_printf("=====================");

    for (uint16_t i = 0; i < cmd_count; i++) {
        USART_printf("%-7s - %s", cmd_list[i].name, cmd_list[i].description);
    }
}