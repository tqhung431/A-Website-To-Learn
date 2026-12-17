/*
 * bitmap.h — Lab 8.2: a bitmap allocator for contiguous, aligned ranges.
 *
 * Kernel equivalents: bitmap_set(), bitmap_clear(), find_next_bit(),
 * find_next_zero_bit() and bitmap_find_next_zero_area() in lib/bitmap.c and
 * lib/find_bit.c; CMA (mm/cma.c) keeps one bit per page this way.
 *
 * Bit n lives in map[n / BITS_PER_LONG], bit n % BITS_PER_LONG. Bits past size in
 * the last word may hold anything: never report them.
 */
#ifndef BITMAP_H
#define BITMAP_H

#include <stdbool.h>
#include <stddef.h>

#define BITS_PER_LONG (8 * sizeof(unsigned long))
#define BITS_TO_LONGS(n) (((n) + BITS_PER_LONG - 1) / BITS_PER_LONG)

static inline bool test_bit(size_t n, const unsigned long *map)
{
	return (map[n / BITS_PER_LONG] >> (n % BITS_PER_LONG)) & 1;
}

/* Set or clear bits start .. start + len - 1. */
void bitmap_set(unsigned long *map, size_t start, size_t len);
void bitmap_clear(unsigned long *map, size_t start, size_t len);

/* Index of the first set (or clear) bit >= start, or size if there is none. */
size_t find_next_bit(const unsigned long *map, size_t size, size_t start);
size_t find_next_zero_bit(const unsigned long *map, size_t size, size_t start);

/*
 * Lowest index >= start where nr clear bits begin, with (index & align_mask) == 0,
 * and index + nr <= size. Returns size if there is none. align_mask is 2^k - 1.
 * (The kernel version returns a value > size instead.)
 */
size_t bitmap_find_next_zero_area(const unsigned long *map, size_t size, size_t start,
				  size_t nr, size_t align_mask);

struct bitmap_pool {
	unsigned long *map; /* BITS_TO_LONGS(nbits) words, 1 = in use */
	size_t nbits;
};

/* First fit of nr bits aligned to 2^align_order. Start index, -EINVAL or -ENOMEM. */
long pool_alloc(struct bitmap_pool *p, size_t nr, unsigned align_order);

/* 0, or -EINVAL (nothing changed) if the range is empty, out of the pool, or not all in use. */
int pool_free(struct bitmap_pool *p, size_t start, size_t nr);

#endif /* BITMAP_H */
