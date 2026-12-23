/*
 * hist.c — Lab 0.1, reference solution: every thread counts into its own private array;
 * the main thread adds the arrays up after joining. No shared writes, so no lock is needed.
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
	size_t base = n / k, extra = n % k;

	*begin = i * base + (i < extra ? i : extra);
	*end = *begin + base + (i < extra ? 1 : 0);
}

struct job {
	const uint8_t *data;
	size_t begin, end;
	uint64_t local[HIST_BINS]; /* written by one thread only */
};

static void *count_slice(void *arg)
{
	struct job *j = arg;

	memset(j->local, 0, sizeof j->local);
	for (size_t i = j->begin; i < j->end; i++)
		j->local[j->data[i]]++;
	return NULL;
}

int hist_parallel(const uint8_t *data, size_t n, unsigned threads, uint64_t out[HIST_BINS])
{
	pthread_t tid[HIST_MAX_THREADS];
	struct job jobs[HIST_MAX_THREADS]; /* 2 KiB each: fine on an 8 MiB stack */

	if (threads == 0 || threads > HIST_MAX_THREADS)
		return -1;
	for (unsigned i = 0; i < threads; i++) {
		jobs[i].data = data;
		hist_slice(n, threads, i, &jobs[i].begin, &jobs[i].end);
		pthread_create(&tid[i], NULL, count_slice, &jobs[i]);
	}
	memset(out, 0, HIST_BINS * sizeof out[0]);
	for (unsigned i = 0; i < threads; i++) {
		pthread_join(tid[i], NULL); /* after this, jobs[i].local is safe to read */
		for (int v = 0; v < HIST_BINS; v++)
			out[v] += jobs[i].local[v];
	}
	return 0;
}
