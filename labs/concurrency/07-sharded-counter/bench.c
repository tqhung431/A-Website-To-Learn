/*
 * bench.c — Lab 7.1: what false sharing costs. make bench (-O2, no sanitizer).
 *
 * T threads each do N relaxed fetch_adds, three ways:
 *   one atomic      every thread on the same counter: true sharing
 *   packed shards   each thread its own counter, but 8 counters share one cache line
 *   padded shards   each thread its own counter on its own 64-byte line
 * Independent of your counter.c: the three layouts are defined here.
 */
#include <pthread.h>
#include <stdalign.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>

#define N 20000000L
#define MAX_T 8

static _Atomic uint64_t one;
static _Atomic uint64_t packed[MAX_T];
static struct {
	alignas(64) _Atomic uint64_t v;
} padded[MAX_T];

struct job {
	_Atomic uint64_t *slot;
};

static void *run(void *arg)
{
	_Atomic uint64_t *slot = ((struct job *)arg)->slot;
	for (long i = 0; i < N; i++)
		atomic_fetch_add_explicit(slot, 1, memory_order_relaxed);
	return NULL;
}

static double now(void)
{
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return ts.tv_sec + ts.tv_nsec / 1e9;
}

static double measure(int t, _Atomic uint64_t *(*slot)(int))
{
	pthread_t th[MAX_T];
	struct job j[MAX_T];
	double start = now();

	for (int i = 0; i < t; i++) {
		j[i].slot = slot(i);
		pthread_create(&th[i], NULL, run, &j[i]);
	}
	for (int i = 0; i < t; i++)
		pthread_join(th[i], NULL);
	return now() - start;
}

static _Atomic uint64_t *slot_one(int i) { (void)i; return &one; }
static _Atomic uint64_t *slot_packed(int i) { return &packed[i]; }
static _Atomic uint64_t *slot_padded(int i) { return &padded[i].v; }

int main(void)
{
	long cpus = sysconf(_SC_NPROCESSORS_ONLN);
	int t = cpus < 2 ? 2 : cpus > 4 ? 4 : (int)cpus;

	printf("%d threads x %ld adds each, %ld CPUs online\n", t, N, cpus);
	if (cpus < 2)
		printf("(one CPU: the threads take turns, so there is no cache line to fight over)\n");
	printf("  %-15s %6.2f s\n", "one atomic", measure(t, slot_one));
	printf("  %-15s %6.2f s\n", "packed shards", measure(t, slot_packed));
	printf("  %-15s %6.2f s\n", "padded shards", measure(t, slot_padded));
	return 0;
}
