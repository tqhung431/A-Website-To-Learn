/*
 * bq.c — Lab 2.1. bq_init, bq_destroy and bq_size are given; write the TODOs.
 */
#include <stdlib.h>

#include "bq.h"

int bq_init(struct bq *q, size_t cap)
{
	if (cap == 0)
		return -1;
	q->buf = malloc(cap * sizeof q->buf[0]);
	if (!q->buf)
		return -1;
	pthread_mutex_init(&q->lock, NULL);
	pthread_cond_init(&q->not_empty, NULL);
	pthread_cond_init(&q->not_full, NULL);
	q->cap = cap;
	q->head = q->count = 0;
	q->closed = false;
	return 0;
}

void bq_destroy(struct bq *q)
{
	pthread_cond_destroy(&q->not_full);
	pthread_cond_destroy(&q->not_empty);
	pthread_mutex_destroy(&q->lock);
	free(q->buf);
	q->buf = NULL;
}

size_t bq_size(struct bq *q)
{
	pthread_mutex_lock(&q->lock);
	size_t n = q->count;
	pthread_mutex_unlock(&q->lock);
	return n;
}


int bq_push(struct bq *q, int item)
{
	/*
	 * TODO:
	 *   lock
	 *   WHILE (full and not closed): pthread_cond_wait(&q->not_full, &q->lock)
	 *       -- a while, not an if: when you wake up, another thread may already have taken
	 *          the free slot, and pthread_cond_wait may also return for no reason at all.
	 *   if closed: unlock, return -1
	 *   store item at buf[(head + count) % cap], count++
	 *   signal not_empty (one waiting consumer can now make progress)
	 *   unlock, return 0
	 */
	(void)q;
	(void)item;
	return -1;
}

int bq_pop(struct bq *q, int *item)
{
	/*
	 * TODO: the mirror image. Wait on not_empty WHILE (empty and not closed). If it is still
	 * empty, the queue is closed: return -1. Otherwise take buf[head], move head on
	 * (modulo cap), count--, signal not_full, return 0.
	 */
	(void)q;
	(void)item;
	return -1;
}

void bq_close(struct bq *q)
{
	/*
	 * TODO: under the lock set closed = true, then BROADCAST both condition variables.
	 * pthread_cond_signal wakes at most one thread; every waiter must see the close.
	 */
	(void)q;
}
