# STM32f072B-DISCO JTAG Support
Created by Garrett Baxter, Zi Wang, Annette Markee, and Austin Fashimpaur.

# DEMO VIDEO
https://drive.google.com/file/d/1FF7RFXrECVISnTsgcVmyAzCIvZspJzAE/view?usp=sharing

## Overview
This mini-project implements JTAG support for the STM32F072B-DISCO. JTAG is an industry standard debug protocol, with features including:

- Identification of chip via ID code
- Register reads and writes, directly viewing and accessing data
- Pin control, setting GPIO pins on/off
- Short detection, detecting if pins are unexpectedly connected

This provides the STM32F0 with near complete control of connected chips with JTAG support. Within the scope of this project, all above functions have been implemented, but with hard-coded terminal commands. Modification will be needed to access a wider range of pins and registers.

## Demonstration Video
Video from demo day belongs here!

## Setup
The following instructions detail how to configure and wire this device.

- USART baud rate: 115,200 (modifiable in lab1.c)
- Wiring:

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

## Diagram
<img width="1397" height="822" alt="TE_diagram" src="https://github.com/user-attachments/assets/cdfaf4ed-ac58-48de-abd2-76924a9f82f3" />



## Commands
Commands are entered into the USART terminal to operate this device.

- `help`: List all commands.
- `idcode`: Retrieve and display JTAG IDCODE of connected device.
- `setboard0`: Blink the LED on board 0.
- `setboard1`: Blink the LED on board 1.
- `short`: Check for short between PB0 and PB1 of connected device.
- `demo`: Enter project demonstration mode.
