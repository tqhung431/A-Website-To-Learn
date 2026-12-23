/*
 * bq.c — Lab 2.1, reference solution.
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
	pthread_mutex_lock(&q->lock);
	while (q->count == q->cap && !q->closed)
		pthread_cond_wait(&q->not_full, &q->lock); /* unlocks while asleep, relocks after */
	if (q->closed) {
		pthread_mutex_unlock(&q->lock);
		return -1;
	}
	q->buf[(q->head + q->count) % q->cap] = item;
	q->count++;
	pthread_cond_signal(&q->not_empty);
	pthread_mutex_unlock(&q->lock);
	return 0;
}

int bq_pop(struct bq *q, int *item)
{
	pthread_mutex_lock(&q->lock);
	while (q->count == 0 && !q->closed)
		pthread_cond_wait(&q->not_empty, &q->lock);
	if (q->count == 0) { /* closed and drained */
		pthread_mutex_unlock(&q->lock);
		return -1;
	}
	*item = q->buf[q->head];
	q->head = (q->head + 1) % q->cap;
	q->count--;
	pthread_cond_signal(&q->not_full);
	pthread_mutex_unlock(&q->lock);
	return 0;
}

void bq_close(struct bq *q)
{
	pthread_mutex_lock(&q->lock);
	q->closed = true;
	pthread_cond_broadcast(&q->not_empty);
	pthread_cond_broadcast(&q->not_full);
	pthread_mutex_unlock(&q->lock);
}
