/* kernel.h — Lab 7.2: a priority scheduler on top of the Lab 7.1 context switch. */
#ifndef KERNEL_H
#define KERNEL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define MAX_PRIO 32 /* 0 (idle) .. 31; one bit each in the ready bitmap */

struct tcb {
	uint32_t *sp;      /* MUST stay first: PendSV_Handler reads and writes it at offset 0 */
	const char *name;
	uint8_t prio;
	uint32_t wake;     /* while delayed: the tick to wake up at */
	struct tcb *next;  /* link in a ready list or in the delay list (never both) */
	uint32_t ran;      /* bit k: the task ran during tick k (main.c's timeline) */
};

extern struct tcb *volatile current;
extern volatile uint32_t ticks;

/* kernel.c (given) */
void kernel_start(void) __attribute__((noreturn));
void task_create(struct tcb *t, const char *name, uint8_t prio, void (*fn)(void *),
		 uint32_t *stack, uint32_t words);
void sleep(uint32_t n);       /* block for n ticks */
void suspend_self(void);      /* block forever */
void schedule(void);          /* called by PendSV_Handler */
void task_exit(void);
uint32_t *stack_init(uint32_t *top, void (*fn)(void *), void *arg); /* switch.c, Lab 7.1 */

/*
 * Yours (sched.c). All are called with interrupts masked (or from SysTick/PendSV), so
 * none of them needs a critical section of its own.
 */
void ready_add(struct tcb *t);         /* append to the tail of ready list t->prio */
void ready_remove(struct tcb *t);      /* take t out of its ready list */
struct tcb *ready_highest(void);       /* head of the highest non-empty list; NULL if none */
void ready_rotate(uint8_t prio);       /* head of list prio goes to its tail */
void delay_add(struct tcb *t, uint32_t wake);  /* insert, keeping the list sorted by wake */
struct tcb *delay_pop_due(uint32_t now);       /* remove and return the first task due; else NULL */

/* Wrap-safe "a is at or after b": right as long as the two are less than 2^31 ticks apart. */
static inline bool tick_reached(uint32_t a, uint32_t b)
{
	return (int32_t)(a - b) >= 0;
}

#endif /* KERNEL_H */
