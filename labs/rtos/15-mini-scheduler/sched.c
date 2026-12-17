#include "kernel.h"

/*
 * TODO (Lab 7.2). One FIFO list per priority, a bitmap of the non-empty ones, and one
 * delay list sorted by wake time. Suggested state:
 *
 *   static struct tcb *ready_head[MAX_PRIO], *ready_tail[MAX_PRIO];
 *   static uint32_t ready_bits;   bit p set <=> list p is not empty
 *   static struct tcb *delayed;   soonest first
 *
 * Compare tick values only with tick_reached() (kernel.h): the counter wraps.
 */

void ready_add(struct tcb *t)
{
	/* TODO step 2: append t at the tail of list t->prio; set bit t->prio. */
	(void)t;
}

void ready_remove(struct tcb *t)
{
	/* TODO step 2: unlink t from list t->prio (fix the tail); clear the bit if empty. */
	(void)t;
}

struct tcb *ready_highest(void)
{
	/* TODO step 3: NULL if no bit is set, else the head of list 31 - __builtin_clz(bits). */
	return NULL;
}

void ready_rotate(uint8_t prio)
{
	/* TODO step 3: with two or more tasks in list prio, move the head to the tail. */
	(void)prio;
}

void delay_add(struct tcb *t, uint32_t wake)
{
	/* TODO step 4: t->wake = wake; insert after every task with an earlier or equal wake. */
	(void)t;
	(void)wake;
}

struct tcb *delay_pop_due(uint32_t now)
{
	/* TODO step 4: if the first task is due (tick_reached(now, wake)), unlink and return it. */
	(void)now;
	return NULL;
}
