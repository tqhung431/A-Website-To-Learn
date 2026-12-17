/*
 * boot.c — vector table and reset handler shared by the RTOS labs.
 *
 * The Cortex-M core reads word 0 of the vector table as the initial stack pointer
 * and word 1 as the address of the reset handler, then starts running it.
 */
#include <stdint.h>

#include "mps2.h"

extern uint32_t _estack, _sdata, _ebss;

void startup_init_memory(void); /* copies .data, zeroes .bss (Lab 0.1) */
int main(void);

void Reset_Handler(void);
void Default_Handler(void);
void HardFault_Handler(void);

/* Handlers a lab may provide; until then they fall through to Default_Handler. */
void NMI_Handler(void) __attribute__((weak, alias("Default_Handler")));
void MemManage_Handler(void) __attribute__((weak, alias("Default_Handler")));
void BusFault_Handler(void) __attribute__((weak, alias("Default_Handler")));
void UsageFault_Handler(void) __attribute__((weak, alias("Default_Handler")));
void SVC_Handler(void) __attribute__((weak, alias("Default_Handler")));
void DebugMon_Handler(void) __attribute__((weak, alias("Default_Handler")));
void PendSV_Handler(void) __attribute__((weak, alias("Default_Handler")));
void SysTick_Handler(void) __attribute__((weak, alias("Default_Handler")));

__attribute__((section(".vectors"), used))
void (*const vector_table[16 + 32])(void) = {
	(void (*)(void))&_estack, /* 0: initial SP */
	Reset_Handler,            /* 1 */
	NMI_Handler,              /* 2 */
	HardFault_Handler,        /* 3 */
	MemManage_Handler,        /* 4 */
	BusFault_Handler,         /* 5 */
	UsageFault_Handler,       /* 6 */
	0, 0, 0, 0,               /* 7-10: reserved */
	SVC_Handler,              /* 11 */
	DebugMon_Handler,         /* 12 */
	0,                        /* 13: reserved */
	PendSV_Handler,           /* 14 */
	SysTick_Handler,          /* 15 */
	/* 16..47: external interrupts (IRQ 0..31), Default_Handler until a lab needs one */
	[16 ... 47] = Default_Handler,
};

void Reset_Handler(void)
{
	/*
	 * Real RAM powers up holding random values; QEMU's is all zeroes, which would hide
	 * a missing .bss clear. Fill .data and .bss with a pattern first, like hardware.
	 */
	for (uint32_t *p = &_sdata; p < &_ebss; p++)
		*p = 0xdeadbeefu;

	startup_init_memory();
	semihost_exit(main());
}

void Default_Handler(void)
{
	uint32_t ipsr;

	__asm__ volatile("mrs %0, ipsr" : "=r"(ipsr));
	uart_puts("\nunexpected exception ");
	uart_putdec(ipsr);
	uart_puts("\n");
	semihost_exit(2);
}

void HardFault_Handler(void)
{
	uart_puts("\nHardFault\n");
	semihost_exit(3);
}
