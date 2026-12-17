#include "kernel.h"

/*
 * TODO (Lab 7.1, step 2). Build the stack a task would have if it had been interrupted
 * just before its first instruction, and return the new stack pointer. From `top` down:
 *
 *   xPSR = 0x01000000 (T bit), PC = fn with bit 0 cleared, LR = task_exit,
 *   R12, R3, R2, R1 = 0, R0 = arg        <- these 8 the hardware pops on exception return
 *   R11 ... R4 = 0                       <- these 8 PendSV_Handler pops by hand
 *
 * 16 words in all.
 */
uint32_t *stack_init(uint32_t *top, void (*fn)(void *), void *arg)
{
	(void)fn;
	(void)arg;
	return top;
}

/*
 * TODO (Lab 7.1, step 3). PendSV_Handler, __attribute__((naked)), in inline assembly:
 *
 *   1. r0 = PSP; push r4-r11 onto it (stmdb r0!, {r4-r11}); current->sp = r0
 *   2. push {r1, lr} (lr is EXC_RETURN); bl schedule; pop {r1, lr}
 *   3. r0 = current->sp; pop r4-r11 from it (ldmia r0!, {r4-r11}); PSP = r0; bx lr
 *
 * Until you write it, the PendSV exception falls through to Default_Handler.
 */
