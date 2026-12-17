#include "kernel.h"

static struct tcb *ready_head[MAX_PRIO], *ready_tail[MAX_PRIO];
static uint32_t ready_bits; /* bit p set <=> ready list p is not empty */
static struct tcb *delayed; /* sorted by wake, soonest first */

void ready_add(struct tcb *t)
{
	t->next = NULL;
	if (ready_tail[t->prio])
		ready_tail[t->prio]->next = t;
	else
		ready_head[t->prio] = t;
	ready_tail[t->prio] = t;
	ready_bits |= 1u << t->prio;
}

void ready_remove(struct tcb *t)
{
	struct tcb **pp = &ready_head[t->prio], *prev = NULL;

	while (*pp && *pp != t) {
		prev = *pp;
		pp = &(*pp)->next;
	}
	if (!*pp)
		return; /* not in the list */
	*pp = t->next;
	if (ready_tail[t->prio] == t)
		ready_tail[t->prio] = prev;
	if (!ready_head[t->prio])
		ready_bits &= ~(1u << t->prio);
	t->next = NULL;
}

struct tcb *ready_highest(void)
{
	if (!ready_bits)
		return NULL;
	return ready_head[31 - __builtin_clz(ready_bits)]; /* one CLZ instruction */
}

void ready_rotate(uint8_t prio)
{
	struct tcb *t = ready_head[prio];

	if (!t || !t->next)
		return; /* zero or one task: nothing to rotate */
	ready_head[prio] = t->next;
	t->next = NULL;
	ready_tail[prio]->next = t;
	ready_tail[prio] = t;
}

void delay_add(struct tcb *t, uint32_t wake)
{
	struct tcb **pp = &delayed;

	t->wake = wake;
	/* After every task due at or before `wake`: equal wake times keep their order. */
	while (*pp && tick_reached(wake, (*pp)->wake))
		pp = &(*pp)->next;
	t->next = *pp;
	*pp = t;
}

struct tcb *delay_pop_due(uint32_t now)
{
	struct tcb *t = delayed;

	if (!t || !tick_reached(now, t->wake))
		return NULL; /* sorted: if the first is not due, none is */
	delayed = t->next;
	t->next = NULL;
	return t;
}
