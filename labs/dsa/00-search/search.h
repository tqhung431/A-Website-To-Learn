#ifndef SEARCH_H
#define SEARCH_H

#include <stddef.h>
#include <stdint.h>

/* Return the index of `key` in a[0..n), or -1 if absent. O(n). */
long linear_search(const int32_t *a, size_t n, int32_t key);

/*
 * Same contract, but `a` must be sorted ascending. O(log n).
 * If `key` appears several times, any matching index is accepted.
 */
long binary_search(const int32_t *a, size_t n, int32_t key);

#endif
