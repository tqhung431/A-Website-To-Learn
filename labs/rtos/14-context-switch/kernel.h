/* kernel.h — Lab 7.1: the smallest preemptive kernel there is. No FreeRTOS in this lab. */
#ifndef KERNEL_H
#define KERNEL_H

#include <stdint.h>

/* A task is a saved stack pointer. Everything else it owns is on that stack. */
struct tcb {
	uint32_t *sp;      /* MUST stay first: PendSV_Handler reads and writes it at offset 0 */
	const char *name;
	struct tcb *next;  /* round robin: a ring of tasks */
};

extern struct tcb *volatile current; /* the task that is running (main.c) */

void schedule(void);  /* main.c: current = current->next. Called by PendSV_Handler */
void task_exit(void); /* main.c: where a task goes if its function returns */

/* Yours (switch.c). */
uint32_t *stack_init(uint32_t *top, void (*fn)(void *), void *arg);
void PendSV_Handler(void);

#endif /* KERNEL_H */
