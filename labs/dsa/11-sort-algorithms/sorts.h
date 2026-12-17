/*
 * Three sorts with the qsort() interface: base, n elements of `size` bytes, and a
 * comparison function returning <0, 0 or >0.
 *
 *   isort  insertion sort   stable    in place   O(n^2), very fast for small or nearly sorted n
 *   msort  merge sort       stable    needs a buffer of n * size bytes   O(n log n) always
 *   hsort  heapsort         UNSTABLE  in place, no recursion   O(n log n) always
 *
 * The kernel's sort() (lib/sort.c) is a heapsort for exactly the reasons in the last
 * row; list_sort() (lib/list_sort.c) is a merge sort, because it must be stable.
 */
#ifndef SORTS_H
#define SORTS_H

#include <stddef.h>

typedef int (*cmp_fn)(const void *a, const void *b);

void isort(void *base, size_t n, size_t size, cmp_fn cmp);
void msort(void *base, size_t n, size_t size, cmp_fn cmp, void *buf);
void hsort(void *base, size_t n, size_t size, cmp_fn cmp);

/* Given (sorts_common.c): swap two elements of `size` bytes, byte by byte. */
void swap_bytes(void *a, void *b, size_t size);

#endif
