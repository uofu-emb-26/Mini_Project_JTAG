# STM32f072B-DISCO JTAG Support
Created by Garrett Baxter, Zi Wang, Annette Markee, and Austin Fashimpaur.

## Overview
This project implements JTAG support for the STM32F072B-DISCO. JTAG is an industry standard for debug ports. This allows the STM32F0 to connect to other chips, accessing test registers and verifying device status.

## Setup
The following instructions detail how to configure and wire this device.

- USART baud rate: 115,200 (modifiable in lab1.c)

```
DISCOVERY - PERIPHERAL
----------------------
     PB10 - USART RX (modifiable in lab1.c)
     PB11 - USART TX (modifiable in lab1.c)
     GND  - USART GND

     PC0  - JTAG TCK
     PC4  - JTAG nRST
     PC5  - JTAG TMS
     PC6  - JTAG TDI
     PC7  - JTAG TDO
```

## Commands
Commands are entered into the USART terminal to operate this device.

- `idcode`: Retrieve and display JTAG IDCODE of connected device.