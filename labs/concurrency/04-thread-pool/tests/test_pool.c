/*
 * Tests for Lab 4.1, under ThreadSanitizer (make). Tasks write plain (non-atomic) results
 * that the main thread reads after pool_wait: TSan checks that pool_wait really orders them.
 * Only the main thread calls CHECK.
 */
#include <stdatomic.h>
#include <stdint.h>
#include <time.h>

#include "check.h"
#include "pool.h"
#include "watchdog.h"

static void sleep_ms(long ms)
{
	struct timespec ts = { ms / 1000, (ms % 1000) * 1000000L };
	nanosleep(&ts, NULL);
}

static atomic_long counter;

static void count_one(void *arg)
{
	(void)arg;
	atomic_fetch_add(&counter, 1);
}

#define N_SQUARES 2000
static long squares[N_SQUARES];

static void square(void *arg)
{
	long i = (long)(intptr_t)arg;
	squares[i] = i * i; /* plain write, read by main after pool_wait */
}

TEST(rejects_bad_sizes)
{
	struct pool p;
	CHECK_EQ(pool_init(&p, 0), -1);
	CHECK_EQ(pool_init(&p, POOL_MAX_THREADS + 1), -1);
}

TEST(runs_every_task_and_wait_orders_results)
{
	struct pool p;
	int rejected = 0;

	atomic_store(&counter, 0);
	pool_init(&p, 4);
	for (int i = 0; i < 10000; i++)
		rejected += pool_submit(&p, count_one, NULL) != 0;
	for (long i = 0; i < N_SQUARES; i++)
		rejected += pool_submit(&p, square, (void *)(intptr_t)i) != 0;
	pool_wait(&p);
	CHECK_EQ(rejected, 0);
	CHECK_EQ(atomic_load(&counter), 10000);
	long bad = 0;
	for (long i = 0; i < N_SQUARES; i++)
		bad += squares[i] != i * i;
	CHECK_EQ(bad, 0);

	for (int i = 0; i < 500; i++) /* the pool can be used again after a wait */
		pool_submit(&p, count_one, NULL);
	pool_wait(&p);
	CHECK_EQ(atomic_load(&counter), 10500);
	pool_destroy(&p);
}

/* Four tasks meet at a barrier: only possible if four workers run them at the same time
 * (a task running under the pool's lock would serialise them; the watchdog fires). */
static pthread_barrier_t meet;

static void meet_others(void *arg)
{
	(void)arg;
	pthread_barrier_wait(&meet);
	atomic_fetch_add(&counter, 1);
}

TEST(tasks_run_in_parallel)
{
	struct pool p;

	atomic_store(&counter, 0);
	pthread_barrier_init(&meet, NULL, 4);
	pool_init(&p, 4);
	for (int i = 0; i < 4; i++)
		pool_submit(&p, meet_others, NULL);
	pool_wait(&p);
	CHECK_EQ(atomic_load(&counter), 4);
	pool_destroy(&p);
	pthread_barrier_destroy(&meet);
}

/* Slow tasks: wait must not return when the queue is empty but tasks are still running. */
static int slow_done[4];

static void slow(void *arg)
{
	sleep_ms(50);
	slow_done[(intptr_t)arg] = 1;
}

TEST(wait_includes_running_tasks)
{
	struct pool p;

	pool_init(&p, 2);
	for (intptr_t i = 0; i < 4; i++)
		pool_submit(&p, slow, (void *)i);
	pool_wait(&p);
	CHECK_EQ(slow_done[0] + slow_done[1] + slow_done[2] + slow_done[3], 4);
	pool_destroy(&p);
}

/* A binary tree of tasks: each task submits two smaller ones. pool_wait must wait for the
 * whole tree, including tasks submitted after it started waiting. */
static struct pool tree_pool;

static void tree(void *arg)
{
	intptr_t depth = (intptr_t)arg;
	atomic_fetch_add(&counter, 1);
	if (depth > 0) {
		pool_submit(&tree_pool, tree, (void *)(depth - 1));
		pool_submit(&tree_pool, tree, (void *)(depth - 1));
	}
}

TEST(tasks_can_submit_tasks)
{
	atomic_store(&counter, 0);
	pool_init(&tree_pool, 4);
	pool_submit(&tree_pool, tree, (void *)(intptr_t)10);
	pool_wait(&tree_pool);
	CHECK_EQ(atomic_load(&counter), 2047); /* 2^11 - 1 tasks */
	pool_destroy(&tree_pool);
}

static void nap_then_count(void *arg)
{
	sleep_ms(50);
	count_one(arg);
}

TEST(destroy_runs_the_queued_tasks)
{
	struct pool p;

	atomic_store(&counter, 0);
	pool_init(&p, 2);
	for (int i = 0; i < 2; i++) /* keep both workers busy, so the rest is still queued */
		pool_submit(&p, nap_then_count, NULL);
	for (int i = 2; i < 1000; i++)
		pool_submit(&p, count_one, NULL);
	pool_destroy(&p); /* no pool_wait: destroy itself must drain the queue */
	CHECK_EQ(atomic_load(&counter), 1000);
}

int main(void)
{
	watchdog(60);
	RUN(rejects_bad_sizes);
	RUN(runs_every_task_and_wait_orders_results);
	RUN(tasks_run_in_parallel);
	RUN(wait_includes_running_tasks);
	RUN(tasks_can_submit_tasks);
	RUN(destroy_runs_the_queued_tasks);
	return check_summary();
}
