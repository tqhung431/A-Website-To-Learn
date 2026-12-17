/*
 * Software timer queue on a binary min-heap: the structure an RTOS tick handler or an
 * event loop uses to find "the next timer to fire" in O(1) and add/cancel in O(log n).
 *
 * No allocation: the caller passes an array of `cap` timer pointers as storage.
 * Each timer remembers its index in the heap (`idx`), so cancel is O(log n) too.
 */
#ifndef TIMERQ_H
#define TIMERQ_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

struct timer {
	uint32_t expires; /* tick at which the timer fires; may wrap around 2^32 */
	uint32_t seq;     /* set by tq_add: breaks ties, so equal deadlines fire in add order */
	long idx;         /* position in the heap, or -1 when not queued */
	void *data;       /* for the user */
};

struct timerq {
	struct timer **heap; /* heap[0] fires first */
	size_t n, cap;
	uint32_t next_seq;
};

/* Wrap-safe "a is earlier than b", like the kernel's time_before() for jiffies.
 * Correct as long as the two ticks are less than 2^31 apart. */
static inline bool tick_before(uint32_t a, uint32_t b)
{
	return (int32_t)(a - b) < 0;
}

/* Heap order: earlier deadline first; for equal deadlines, smaller seq first. */
static inline bool timer_less(const struct timer *a, const struct timer *b)
{
	if (a->expires != b->expires)
		return tick_before(a->expires, b->expires);
	return tick_before(a->seq, b->seq);
}

/* Given (timerq_common.c). */
int tq_init(struct timerq *q, struct timer **storage, size_t cap);
void timer_init(struct timer *t, void *data);
struct timer *tq_peek(const struct timerq *q); /* earliest timer, or NULL */
bool tq_check(const struct timerq *q);         /* heap property and idx fields valid? */

/* Lab 4.1 (timerq.c). */

/* Queue t to fire at `expires`. 0, -EBUSY if t is already queued, -ENOSPC if full. */
int tq_add(struct timerq *q, struct timer *t, uint32_t expires);

/* Remove t from the queue. 0, or -ENOENT if it is not queued (in this queue). */
int tq_cancel(struct timerq *q, struct timer *t);

/* Remove and return the earliest timer if it has expired (expires <= now, wrap-safe),
 * else NULL. Call in a loop from the tick handler. */
struct timer *tq_pop_expired(struct timerq *q, uint32_t now);

#endif
