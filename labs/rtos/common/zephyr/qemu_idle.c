/*
 * qemu_idle.c — built into every Zephyr lab (CONFIG_ELAB_QEMU_IDLE; this directory is a
 * Zephyr module, see zephyr/module.yml). Under QEMU's -icount with sleep=off, WFI often
 * misses the first expiry of a CMSDK timer and wakes one period late. Zephyr's idle
 * thread calls this hook with interrupts masked just before WFI; it waits for a pending
 * interrupt by polling instead, and returns false so that WFI is skipped. On real
 * hardware, set CONFIG_ELAB_QEMU_IDLE=n.
 */
#include <stdbool.h>
#include <stdint.h>

#define NVIC_ISER0 (*(volatile uint32_t *)0xE000E100)
#define NVIC_ISPR0 (*(volatile uint32_t *)0xE000E200)
#define SCB_ICSR   (*(volatile uint32_t *)0xE000ED04)
#define ICSR_PENDSTSET (1u << 26)

bool z_arm_on_enter_cpu_idle(void)
{
	while ((NVIC_ISPR0 & NVIC_ISER0) == 0u && (SCB_ICSR & ICSR_PENDSTSET) == 0u) {
	}
	return false;
}
