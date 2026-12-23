/*
 * pool.c — Lab 4.1, reference solution.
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

	pthread_mutex_lock(&p->m);
	for (;;) {
		while (!p->head && !p->stopping)
			pthread_cond_wait(&p->has_work, &p->m);
		if (!p->head) /* stopping, and nothing left to run */
			break;
		struct task *t = p->head;
		p->head = t->next;
		if (!p->head)
			p->tail = NULL;
		pthread_mutex_unlock(&p->m);

		t->fn(t->arg); /* outside the lock: other workers keep going */
		free(t);

		pthread_mutex_lock(&p->m);
		if (--p->pending == 0)
			pthread_cond_broadcast(&p->all_done);
	}
	pthread_mutex_unlock(&p->m);
	return NULL;
}

int pool_submit(struct pool *p, task_fn fn, void *arg)
{
	struct task *t = malloc(sizeof *t);

	if (!t)
		return -1;
	*t = (struct task){ .fn = fn, .arg = arg, .next = NULL };
	pthread_mutex_lock(&p->m);
	if (p->stopping) {
		pthread_mutex_unlock(&p->m);
		free(t);
		return -1;
	}
	if (p->tail)
		p->tail->next = t;
	else
		p->head = t;
	p->tail = t;
	p->pending++;
	pthread_cond_signal(&p->has_work);
	pthread_mutex_unlock(&p->m);
	return 0;
}

void pool_wait(struct pool *p)
{
	pthread_mutex_lock(&p->m);
	while (p->pending > 0)
		pthread_cond_wait(&p->all_done, &p->m);
	pthread_mutex_unlock(&p->m);
}

void pool_destroy(struct pool *p)
{
	pthread_mutex_lock(&p->m);
	p->stopping = true;
	pthread_cond_broadcast(&p->has_work);
	pthread_mutex_unlock(&p->m);
	for (unsigned i = 0; i < p->n; i++)
		pthread_join(p->threads[i], NULL);
	pthread_cond_destroy(&p->all_done);
	pthread_cond_destroy(&p->has_work);
	pthread_mutex_destroy(&p->m);
}
