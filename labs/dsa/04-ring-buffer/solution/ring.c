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

uint32_t ring_count(struct ring *r)
{
	uint32_t head = atomic_load_explicit(&r->head, memory_order_acquire);
	uint32_t tail = atomic_load_explicit(&r->tail, memory_order_acquire);

	return head - tail; /* modulo 2^32: correct even after the counters wrap */
}

uint32_t ring_space(struct ring *r)
{
	return r->size - ring_count(r);
}

bool ring_put(struct ring *r, uint8_t b)
{
	uint32_t head = atomic_load_explicit(&r->head, memory_order_relaxed); /* ours */
	uint32_t tail = atomic_load_explicit(&r->tail, memory_order_acquire); /* theirs */

	if (head - tail == r->size)
		return false;
	r->buf[head & r->mask] = b;
	/* release: the byte above becomes visible before the new head does */
	atomic_store_explicit(&r->head, head + 1, memory_order_release);
	return true;
}

bool ring_get(struct ring *r, uint8_t *b)
{
	uint32_t tail = atomic_load_explicit(&r->tail, memory_order_relaxed); /* ours */
	uint32_t head = atomic_load_explicit(&r->head, memory_order_acquire); /* theirs */

	if (head == tail)
		return false;
	*b = r->buf[tail & r->mask];
	/* release: we finished reading the slot before handing it back */
	atomic_store_explicit(&r->tail, tail + 1, memory_order_release);
	return true;
}

uint32_t ring_write(struct ring *r, const uint8_t *src, uint32_t n)
{
	uint32_t head = atomic_load_explicit(&r->head, memory_order_relaxed);
	uint32_t tail = atomic_load_explicit(&r->tail, memory_order_acquire);
	uint32_t space = r->size - (head - tail);
	uint32_t off = head & r->mask, first;

	if (n > space)
		n = space;
	first = r->size - off; /* bytes until the end of buf */
	if (first > n)
		first = n;
	memcpy(r->buf + off, src, first);
	memcpy(r->buf, src + first, n - first); /* wrapped part, may be 0 bytes */
	atomic_store_explicit(&r->head, head + n, memory_order_release);
	return n;
}

uint32_t ring_read(struct ring *r, uint8_t *dst, uint32_t n)
{
	uint32_t tail = atomic_load_explicit(&r->tail, memory_order_relaxed);
	uint32_t head = atomic_load_explicit(&r->head, memory_order_acquire);
	uint32_t avail = head - tail;
	uint32_t off = tail & r->mask, first;

	if (n > avail)
		n = avail;
	first = r->size - off;
	if (first > n)
		first = n;
	memcpy(dst, r->buf + off, first);
	memcpy(dst + first, r->buf, n - first);
	atomic_store_explicit(&r->tail, tail + n, memory_order_release);
	return n;
}
