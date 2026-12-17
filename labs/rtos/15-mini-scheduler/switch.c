/* switch.c — Lab 7.2 (given): stack_init and PendSV_Handler, the Lab 7.1 solution. */
#include "kernel.h"

uint32_t *stack_init(uint32_t *top, void (*fn)(void *), void *arg)
{
	uint32_t *sp = top;

	/* What the hardware pops on exception return, highest address first. */
	*--sp = 0x01000000u;                /* xPSR: T bit, the CPU runs Thumb code only */
	*--sp = (uint32_t)fn & ~1u;         /* PC: where the task starts */
	*--sp = (uint32_t)task_exit;        /* LR: where it goes if fn returns */
	*--sp = 0;                          /* R12 */
	*--sp = 0;                          /* R3 */
	*--sp = 0;                          /* R2 */
	*--sp = 0;                          /* R1 */
	*--sp = (uint32_t)arg;              /* R0: the task's argument */
	/* What PendSV_Handler pops by hand: R11 down to R4. */
	for (int i = 0; i < 8; i++)
		*--sp = 0;
	return sp;
}

__attribute__((naked)) void PendSV_Handler(void)
{
	__asm__ volatile(
		"mrs   r0, psp          \n" /* the task's stack, R0-R3, R12, LR, PC, xPSR already on it */
		"stmdb r0!, {r4-r11}    \n" /* push the rest */
		"ldr   r1, =current     \n"
		"ldr   r2, [r1]         \n"
		"str   r0, [r2]         \n" /* current->sp = r0 */
		"push  {r1, lr}         \n" /* lr holds EXC_RETURN; schedule() would overwrite it */
		"bl    schedule         \n"
		"pop   {r1, lr}         \n"
		"ldr   r2, [r1]         \n" /* the new current */
		"ldr   r0, [r2]         \n" /* r0 = current->sp */
		"ldmia r0!, {r4-r11}    \n"
		"msr   psp, r0          \n"
		"bx    lr               \n" /* exception return: the hardware pops the rest */
		".ltorg                 \n");
}
