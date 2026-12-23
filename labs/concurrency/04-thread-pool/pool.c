/*
 * pool.c — Lab 4.1. pool_init is given. The starter workers exit at once and nothing can be
 * submitted. Write the TODOs.
 */
#include <stdlib.h>

#include "pool.h"

int pool_init(struct pool *p, unsigned n)
{
	if (n == 0 || n > POOL_MAX_THREADS)
		return -1;
	pthread_mutex_init(&p->m, NULL);
	pthread_cond_init(&p->has_work, NULL);
	pthread_cond_init(&p->all_done, NULL);
	p->head = p->tail = NULL;
	p->pending = 0;
	p->stopping = false;
	p->n = n;
	for (unsigned i = 0; i < n; i++)
		pthread_create(&p->threads[i], NULL, pool_worker, p);
	return 0;
}


void *pool_worker(void *arg)
{
	struct pool *p = arg;

	/*
	 * TODO, with p->m held except while a task runs:
	 *   for (;;) {
	 *       while (no task && !stopping) wait on has_work
	 *       if (no task)            -> stopping and the queue is drained: unlock, return
	 *       take the head task; unlock
	 *       run it: t->fn(t->arg); free(t)     <- OUTSIDE the lock, so tasks run in parallel
	 *       lock; pending--; if pending == 0, broadcast all_done
	 *   }
	 * Decrement pending only AFTER the task ran: pool_wait must also wait for running tasks.
	 */
	(void)p;
	return NULL;
}

int pool_submit(struct pool *p, task_fn fn, void *arg)
{
	/*
	 * TODO: malloc a struct task (fn, arg, next = NULL); lock; if stopping, unlock, free
	 * and return -1; append at tail; pending++; signal has_work; unlock; return 0.
	 */
	(void)p;
	(void)fn;
	(void)arg;
	return -1;
}

void pool_wait(struct pool *p)
{
	/* TODO: lock; WHILE (pending > 0) wait on all_done; unlock. */
	(void)p;
}

void pool_destroy(struct pool *p)
{
	/*
	 * TODO: lock; stopping = true; BROADCAST has_work (every idle worker must see it);
	 * unlock. Then join all p->n threads, and destroy the mutex and condition variables.
	 * Workers keep taking tasks until the queue is empty, so queued tasks still run.
	 */
	for (unsigned i = 0; i < p->n; i++)
		pthread_join(p->threads[i], NULL);
}
