/*
 * hist.c — Lab 0.1. This first version is WRONG on purpose: every thread adds into the same
 * array `out`, and `out[v]++` is a read, an add and a write that another thread can slip
 * in between. Run `make race` to see counts go missing and `make` to see ThreadSanitizer
 * name the race. Then fix hist_parallel (see the TODO).
 */
#include <pthread.h>
#include <string.h>

#include "hist.h"

void hist_serial(const uint8_t *data, size_t n, uint64_t out[HIST_BINS])
{
	memset(out, 0, HIST_BINS * sizeof out[0]);
	for (size_t i = 0; i < n; i++)
		out[data[i]]++;
}

void hist_slice(size_t n, unsigned k, unsigned i, size_t *begin, size_t *end)
{
	/* The first n % k slices get one extra byte: sizes differ by at most one. */
	size_t base = n / k, extra = n % k;

	*begin = i * base + (i < extra ? i : extra);
	*end = *begin + base + (i < extra ? 1 : 0);
}

struct job {
	const uint8_t *data;
	size_t begin, end;
	uint64_t *out; /* shared by every thread: this is the bug */
};

static void *count_slice(void *arg)
{
	struct job *j = arg;

	for (size_t i = j->begin; i < j->end; i++)
		j->out[j->data[i]]++; /* data race: read-modify-write on shared memory */
	return NULL;
}

int hist_parallel(const uint8_t *data, size_t n, unsigned threads, uint64_t out[HIST_BINS])
{
	pthread_t tid[HIST_MAX_THREADS];
	struct job jobs[HIST_MAX_THREADS];

	if (threads == 0 || threads > HIST_MAX_THREADS)
		return -1;
	memset(out, 0, HIST_BINS * sizeof out[0]);
	for (unsigned i = 0; i < threads; i++) {
		jobs[i] = (struct job){ .data = data, .out = out };
		hist_slice(n, threads, i, &jobs[i].begin, &jobs[i].end);
		pthread_create(&tid[i], NULL, count_slice, &jobs[i]);
	}
	for (unsigned i = 0; i < threads; i++)
		pthread_join(tid[i], NULL);

	/*
	 * TODO: remove the race without a lock. Give every job its own uint64_t local[HIST_BINS]
	 * (zeroed), let count_slice count into that, and after ALL threads are joined add the
	 * locals into out. pthread_join is the synchronisation: everything a thread wrote is
	 * visible to the thread that joined it.
	 */
	return 0;
}
