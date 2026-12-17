#include "mps2.h"

void uart_init(void)
{
	UART_BAUDDIV = MPS2_SYSCLK_HZ / 115200; /* 217; QEMU only checks it is >= 16 */
	UART_CTRL = UART_CTRL_TXEN;
}

void uart_putc(char c)
{
	while (UART_STATE & UART_STATE_TXFULL)
		; /* wait for room in the transmit buffer */
	UART_DATA = (uint8_t)c;
}
