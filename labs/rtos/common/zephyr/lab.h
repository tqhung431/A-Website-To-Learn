/* lab.h — helpers shared by the Zephyr labs (Module 9). */
#ifndef LAB_H
#define LAB_H

#include <stdint.h>

/* End the QEMU run with an exit code, through Arm semihosting (SYS_EXIT_EXTENDED). */
static inline __attribute__((noreturn)) void lab_exit(int code)
{
	volatile uint32_t block[2] = { 0x20026, (uint32_t)code };
	register uint32_t r0 __asm__("r0") = 0x20;
	register volatile uint32_t *r1 __asm__("r1") = block;

	__asm__ volatile("bkpt 0xab" : : "r"(r0), "r"(r1) : "memory");
	for (;;)
		;
}

/*
 * The CMSDK dual timer, free-running at 25 MHz: a clock the kernel does not use. Only
 * for checking the kernel's own idea of time in these labs.
 */
static inline void wall_start(void)
{
	*(volatile uint32_t *)0x40002000 = 0xffffffffu; /* LOAD */
	*(volatile uint32_t *)0x40002008 = 0x82;        /* enabled, free-running, 32-bit */
}

static inline uint32_t wall_ms(void)
{
	return (0xffffffffu - *(volatile uint32_t *)0x40002004) / 25000;
}

#endif /* LAB_H */
