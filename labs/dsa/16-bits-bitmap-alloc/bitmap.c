#include <errno.h>

#include "bitmap.h"

/*
 * TODO (Lab 8.2).
 *
 * bitmap_set / bitmap_clear: first word with a mask from start % BITS_PER_LONG upward,
 *     whole words with ~0UL, last word with a mask below end % BITS_PER_LONG.
 * find_next_bit / find_next_zero_bit: look at a word at a time. For "zero", invert the
 *     word. Mask off bits below start in the first word, skip words that are 0, then
 *     __builtin_ctzl(w) (the kernel's __ffs) gives the bit. Never return a bit >= size,
 *     and never read map[BITS_TO_LONGS(size)].
 * bitmap_find_next_zero_area: first zero >= start, round up to the alignment; if a set
 *     bit sits inside [index, index + nr), search again from just after it.
 * pool_alloc: -EINVAL for nr == 0 or align_order >= BITS_PER_LONG; -ENOMEM if no area.
 * pool_free:  -EINVAL unless the whole range is inside the pool and in use.
 */

void bitmap_set(unsigned long *map, size_t start, size_t len)
{
	(void)map;
	(void)start;
	(void)len;
}

void bitmap_clear(unsigned long *map, size_t start, size_t len)
{
	(void)map;
	(void)start;
	(void)len;
}

size_t find_next_bit(const unsigned long *map, size_t size, size_t start)
{
	(void)map;
	(void)start;
	return size;
}

size_t find_next_zero_bit(const unsigned long *map, size_t size, size_t start)
{
	(void)map;
	(void)start;
	return size;
}

size_t bitmap_find_next_zero_area(const unsigned long *map, size_t size, size_t start,
				  size_t nr, size_t align_mask)
{
	(void)map;
	(void)start;
	(void)nr;
	(void)align_mask;
	return size;
}

long pool_alloc(struct bitmap_pool *p, size_t nr, unsigned align_order)
{
	(void)p;
	(void)nr;
	(void)align_order;
	return -ENOSYS;
}

int pool_free(struct bitmap_pool *p, size_t start, size_t nr)
{
	(void)p;
	(void)start;
	(void)nr;
	return -ENOSYS;
}
