/*
 * bq.h — Lab 2.1: a bounded blocking queue of ints, for producers and consumers.
 *
 * push waits while the queue is full; pop waits while it is empty. close() says "no more
 * items": waiting threads wake up, pushes fail, and pops drain what is left, then fail.
 * One mutex protects every field; two condition variables let threads sleep until the
 * state they need. You write bq_push, bq_pop and bq_close in bq.c.
 */
#ifndef BQ_H
#define BQ_H

#include <pthread.h>
#include <stdbool.h>
#include <stddef.h>

struct bq {
	pthread_mutex_t lock;
	pthread_cond_t not_empty; /* wait here for "an item, or closed" */
	pthread_cond_t not_full;  /* wait here for "a free slot, or closed" */
	int *buf;
	size_t cap;   /* slots in buf */
	size_t head;  /* index of the oldest item */
	size_t count; /* items stored: buf[(head + i) % cap] for i < count */
	bool closed;
};

/* Given. 0, or -1 if cap is 0 or out of memory. */
int bq_init(struct bq *q, size_t cap);
void bq_destroy(struct bq *q);
/* Given. Items stored right now. */
size_t bq_size(struct bq *q);

/* Add `item` at the back, waiting while the queue is full. 0, or -1 if the queue is (or
 * becomes, while waiting) closed: the item is then NOT added. */
int bq_push(struct bq *q, int item);

/* Take the front item into *item, waiting while the queue is empty and open. 0, or -1 once
 * the queue is closed AND empty. */
int bq_pop(struct bq *q, int *item);

/* No more pushes. Wake every waiting thread. Items already queued can still be popped. */
void bq_close(struct bq *q);

#endif /* BQ_H */
