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

/* External interrupts: IRQn_Handler for IRQ n (mps2.h names the ones the labs use). */
void IRQ0_Handler(void) __attribute__((weak, alias("Default_Handler")));
void IRQ1_Handler(void) __attribute__((weak, alias("Default_Handler")));
void IRQ2_Handler(void) __attribute__((weak, alias("Default_Handler")));
void IRQ3_Handler(void) __attribute__((weak, alias("Default_Handler")));
void IRQ4_Handler(void) __attribute__((weak, alias("Default_Handler")));
void IRQ5_Handler(void) __attribute__((weak, alias("Default_Handler")));
void IRQ6_Handler(void) __attribute__((weak, alias("Default_Handler")));
void IRQ7_Handler(void) __attribute__((weak, alias("Default_Handler")));
void IRQ8_Handler(void) __attribute__((weak, alias("Default_Handler")));
void IRQ9_Handler(void) __attribute__((weak, alias("Default_Handler")));
void IRQ10_Handler(void) __attribute__((weak, alias("Default_Handler")));
void IRQ11_Handler(void) __attribute__((weak, alias("Default_Handler")));
void IRQ12_Handler(void) __attribute__((weak, alias("Default_Handler")));
void IRQ13_Handler(void) __attribute__((weak, alias("Default_Handler")));
void IRQ14_Handler(void) __attribute__((weak, alias("Default_Handler")));
void IRQ15_Handler(void) __attribute__((weak, alias("Default_Handler")));
void IRQ16_Handler(void) __attribute__((weak, alias("Default_Handler")));
void IRQ17_Handler(void) __attribute__((weak, alias("Default_Handler")));
void IRQ18_Handler(void) __attribute__((weak, alias("Default_Handler")));
void IRQ19_Handler(void) __attribute__((weak, alias("Default_Handler")));
void IRQ20_Handler(void) __attribute__((weak, alias("Default_Handler")));
void IRQ21_Handler(void) __attribute__((weak, alias("Default_Handler")));
void IRQ22_Handler(void) __attribute__((weak, alias("Default_Handler")));
void IRQ23_Handler(void) __attribute__((weak, alias("Default_Handler")));
void IRQ24_Handler(void) __attribute__((weak, alias("Default_Handler")));
void IRQ25_Handler(void) __attribute__((weak, alias("Default_Handler")));
void IRQ26_Handler(void) __attribute__((weak, alias("Default_Handler")));
void IRQ27_Handler(void) __attribute__((weak, alias("Default_Handler")));
void IRQ28_Handler(void) __attribute__((weak, alias("Default_Handler")));
void IRQ29_Handler(void) __attribute__((weak, alias("Default_Handler")));
void IRQ30_Handler(void) __attribute__((weak, alias("Default_Handler")));
void IRQ31_Handler(void) __attribute__((weak, alias("Default_Handler")));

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
	/* 16..47: external interrupts IRQ 0..31 */
	IRQ0_Handler,
	IRQ1_Handler,
	IRQ2_Handler,
	IRQ3_Handler,
	IRQ4_Handler,
	IRQ5_Handler,
	IRQ6_Handler,
	IRQ7_Handler,
	IRQ8_Handler,
	IRQ9_Handler,
	IRQ10_Handler,
	IRQ11_Handler,
	IRQ12_Handler,
	IRQ13_Handler,
	IRQ14_Handler,
	IRQ15_Handler,
	IRQ16_Handler,
	IRQ17_Handler,
	IRQ18_Handler,
	IRQ19_Handler,
	IRQ20_Handler,
	IRQ21_Handler,
	IRQ22_Handler,
	IRQ23_Handler,
	IRQ24_Handler,
	IRQ25_Handler,
	IRQ26_Handler,
	IRQ27_Handler,
	IRQ28_Handler,
	IRQ29_Handler,
	IRQ30_Handler,
	IRQ31_Handler,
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
