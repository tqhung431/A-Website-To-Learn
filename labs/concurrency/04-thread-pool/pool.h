/*
 * pool.h — Lab 4.1: a fixed-size thread pool.
 *
 * n worker threads take tasks from one queue and run them. pool_submit adds a task;
 * pool_wait blocks until every task submitted so far has FINISHED (not just left the
 * queue); pool_destroy runs whatever is still queued, then stops and joins the workers.
 * Tasks may submit more tasks. You write pool_worker, pool_submit, pool_wait and
 * pool_destroy in pool.c.
 */
#ifndef POOL_H
#define POOL_H

#include <pthread.h>
#include <stdbool.h>
#include <stddef.h>

#define POOL_MAX_THREADS 64

typedef void (*task_fn)(void *arg);

struct task {
	task_fn fn;
	void *arg;
	struct task *next;
};

struct pool {
	pthread_mutex_t m;        /* protects every field below except threads/n */
	pthread_cond_t has_work;  /* workers wait here: "a task, or stopping" */
	pthread_cond_t all_done;  /* pool_wait waits here: "pending == 0" */
	struct task *head, *tail; /* FIFO queue of tasks not started yet */
	size_t pending;           /* tasks submitted and not finished: queued + running */
	bool stopping;            /* pool_destroy was called */
	pthread_t threads[POOL_MAX_THREADS];
	unsigned n;
};

/* Given: start n (1..64) workers, each running pool_worker(p). 0, or -1 on bad n. */
int pool_init(struct pool *p, unsigned n);

/* The body of every worker thread. */
void *pool_worker(void *arg);

/* Queue fn(arg). 0, or -1 if the pool is stopping or out of memory. */
int pool_submit(struct pool *p, task_fn fn, void *arg);

/* Wait until pending == 0: every task submitted so far has finished. */
void pool_wait(struct pool *p);

/* Run the tasks still queued, stop the workers, join them, free what is left. */
void pool_destroy(struct pool *p);

#endif /* POOL_H */
