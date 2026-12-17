#include <errno.h>
#include <string.h>

#include "ring.h"

int ring_init(struct ring *r, uint8_t *storage, uint32_t size)
{
	if (size == 0 || (size & (size - 1)) != 0 || size > (1u << 31))
		return -EINVAL;
	r->buf = storage;
	r->size = size;
	r->mask = size - 1;
	atomic_init(&r->head, 0);
	atomic_init(&r->tail, 0);
	return 0;
}

void ring_reset_to(struct ring *r, uint32_t start)
{
	atomic_store(&r->head, start);
	atomic_store(&r->tail, start);
}

/*
 * TODO (Lab 2.2). Rules for the memory orders:
 *  - The side that OWNS a counter reads it with memory_order_relaxed.
 *  - Reading the OTHER side's counter uses memory_order_acquire.
 *  - Publishing your own counter AFTER touching buf uses memory_order_release.
 */

uint32_t ring_count(struct ring *r)
{
	/* TODO: head - tail (unsigned subtraction handles wrap-around). */
	(void)r;
	return 0;
}

uint32_t ring_space(struct ring *r)
{
	/* TODO */
	(void)r;
	return 0;
}

bool ring_put(struct ring *r, uint8_t b)
{
	/* TODO: full if head - tail == size; else buf[head & mask] = b; publish head + 1. */
	(void)r;
	(void)b;
	return false;
}

bool ring_get(struct ring *r, uint8_t *b)
{
	/* TODO: empty if head == tail; else read buf[tail & mask]; publish tail + 1. */
	(void)r;
	(void)b;
	return false;
}

uint32_t ring_write(struct ring *r, const uint8_t *src, uint32_t n)
{
	/* TODO: copy min(n, space) bytes with at most two memcpy() calls (the data may
	 * wrap past the end of buf), then publish head once. */
	(void)r;
	(void)src;
	(void)n;
	return 0;
}

uint32_t ring_read(struct ring *r, uint8_t *dst, uint32_t n)
{
	/* TODO: mirror image of ring_write. */
	(void)r;
	(void)dst;
	(void)n;
	return 0;
}
