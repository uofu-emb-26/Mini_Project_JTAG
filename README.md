# Mini_Project_JTAG
## Team Members
-  Garrett Baxter
-  Zi Wang
-  Annette Markee
-  Austin Fashimpaur

## Setup
The following instructions detail how to configure and wire this device.

- USART baud rate: 115,200

```
DISCOVERY - PERIPHERAL
----------------------
     PB10 - USART RX
     PB11 - USART TX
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