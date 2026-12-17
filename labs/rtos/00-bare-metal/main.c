/* main.c — Lab 0.1 (given): checks that startup, UART and SysTick work. */
#include <stdint.h>

#include "mps2.h"

void systick_start(uint32_t hz);

static volatile uint32_t magic = 0x12345678u; /* .data: needs its initial value copied */
static volatile uint32_t zeroed;              /* .bss: must start at 0 */
static volatile uint32_t ticks;               /* .bss, counted by the interrupt below */

void SysTick_Handler(void)
{
	ticks++;
}

static int check(const char *what, uint32_t got, uint32_t want)
{
	uart_puts(what);
	uart_puthex(got);
	uart_puts(got == want ? "  ok\n" : "  WRONG\n");
	return got == want;
}

int main(void)
{
	int ok = 1;

	uart_init();
	uart_puts("Embedded Lab: Cortex-M3 on QEMU mps2-an385\n");
	ok &= check(".data  magic  = ", magic, 0x12345678u);
	ok &= check(".bss   zeroed = ", zeroed, 0);

	systick_start(1000);
	while (ticks < 100)
		__asm__ volatile("wfi"); /* sleep until the next interrupt */
	uart_puts("SysTick: 100 ticks at 1000 Hz, reload ");
	uart_putdec(*(volatile uint32_t *)0xE000E014);
	uart_puts("\n");
	ok &= (*(volatile uint32_t *)0xE000E014 == 24999);

	uart_puts(ok ? "all checks passed\n" : "some checks FAILED\n");
	return ok ? 0 : 1;
}
