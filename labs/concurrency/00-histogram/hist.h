/*
 * hist.h — Lab 0.1: count byte values with several threads.
 *
 * hist_serial() is given. You write hist_parallel() in hist.c: the same answer, computed by
 * `threads` threads that each take one slice of the data.
 */
#ifndef HIST_H
#define HIST_H

#include <stddef.h>
#include <stdint.h>

#define HIST_BINS 256
#define HIST_MAX_THREADS 64

/* out[v] = how many bytes of data[0..n) equal v. One thread. */
void hist_serial(const uint8_t *data, size_t n, uint64_t out[HIST_BINS]);

/*
 * Same result as hist_serial, with `threads` threads (1..HIST_MAX_THREADS). Every thread
 * gets a slice of about n / threads bytes; the slices cover data exactly once, also when n
 * does not divide evenly and when there are more threads than bytes.
 * Returns 0, or -1 (out untouched) if threads is 0 or above HIST_MAX_THREADS.
 */
int hist_parallel(const uint8_t *data, size_t n, unsigned threads, uint64_t out[HIST_BINS]);

/* Byte range [begin, end) of slice i out of k, for n bytes. Given in hist.c. */
void hist_slice(size_t n, unsigned k, unsigned i, size_t *begin, size_t *end);

#endif /* HIST_H */
