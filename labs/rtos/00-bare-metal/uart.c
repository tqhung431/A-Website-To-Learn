#include "mps2.h"

/*
 * TODO (Lab 0.1). Registers are in mps2.h.
 *
 * uart_init: set BAUDDIV for 115200 baud from the 25 MHz clock (clock / baud), then
 *            enable the transmitter in CTRL. A UART with TX disabled drops every byte.
 * uart_putc: wait while STATE says the transmit buffer is full, then write the byte
 *            to DATA.
 */
void uart_init(void)
{
}

void uart_putc(char c)
{
	(void)c;
}
