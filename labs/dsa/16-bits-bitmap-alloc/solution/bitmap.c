#include <errno.h>

#include "bitmap.h"

/* Mask of the bits from position start % BITS_PER_LONG up to the top of the word. */
#define FIRST_WORD_MASK(start) (~0UL << ((start) % BITS_PER_LONG))
/* Mask of the bits below position end % BITS_PER_LONG; all ones if end is word-aligned. */
#define LAST_WORD_MASK(end) (~0UL >> (-(end) % BITS_PER_LONG))

void bitmap_set(unsigned long *map, size_t start, size_t len)
{
	size_t end = start + len, i = start / BITS_PER_LONG;
	unsigned long mask = FIRST_WORD_MASK(start);

	if (!len)
		return;
	/* Whole words in the middle are one store each, not BITS_PER_LONG of them. */
	while (i < (end - 1) / BITS_PER_LONG) {
		map[i++] |= mask;
		mask = ~0UL;
	}
	map[i] |= mask & LAST_WORD_MASK(end);
}

void bitmap_clear(unsigned long *map, size_t start, size_t len)
{
	size_t end = start + len, i = start / BITS_PER_LONG;
	unsigned long mask = FIRST_WORD_MASK(start);

	if (!len)
		return;
	while (i < (end - 1) / BITS_PER_LONG) {
		map[i++] &= ~mask;
		mask = ~0UL;
	}
	map[i] &= ~(mask & LAST_WORD_MASK(end));
}

/* One routine for both searches: invert = ~0UL turns "find zero" into "find one". */
static size_t find_next(const unsigned long *map, size_t size, size_t start, unsigned long invert)
{
	size_t i;
	unsigned long w;

	if (start >= size)
		return size;
	i = start / BITS_PER_LONG;
	w = (map[i] ^ invert) & FIRST_WORD_MASK(start);
	while (!w) {
		if (++i >= BITS_TO_LONGS(size))
			return size;
		w = map[i] ^ invert;
	}
	start = i * BITS_PER_LONG + (size_t)__builtin_ctzl(w);
	return start < size ? start : size; /* the hit may be padding past size */
}

size_t find_next_bit(const unsigned long *map, size_t size, size_t start)
{
	return find_next(map, size, start, 0);
}

size_t find_next_zero_bit(const unsigned long *map, size_t size, size_t start)
{
	return find_next(map, size, start, ~0UL);
}

size_t bitmap_find_next_zero_area(const unsigned long *map, size_t size, size_t start,
				  size_t nr, size_t align_mask)
{
	size_t index, end, busy;

	for (;;) {
		index = find_next_zero_bit(map, size, start);
		index = (index + align_mask) & ~align_mask;
		if (index >= size || nr > size - index) /* not index + nr > size: no overflow */
			return size;
		end = index + nr;
		busy = find_next_bit(map, end, index);
		if (busy >= end)
			return index;
		start = busy + 1; /* every aligned start up to busy overlaps it */
	}
}

long pool_alloc(struct bitmap_pool *p, size_t nr, unsigned align_order)
{
	size_t start;

	if (!nr || align_order >= BITS_PER_LONG)
		return -EINVAL;
	start = bitmap_find_next_zero_area(p->map, p->nbits, 0, nr, (1UL << align_order) - 1);
	if (start >= p->nbits)
		return -ENOMEM;
	bitmap_set(p->map, start, nr);
	return (long)start;
}

int pool_free(struct bitmap_pool *p, size_t start, size_t nr)
{
	if (!nr || start >= p->nbits || nr > p->nbits - start)
		return -EINVAL;
	/* Freeing something that is not allocated is a bug in the caller: refuse it. */
	if (find_next_zero_bit(p->map, start + nr, start) < start + nr)
		return -EINVAL;
	bitmap_clear(p->map, start, nr);
	return 0;
}
