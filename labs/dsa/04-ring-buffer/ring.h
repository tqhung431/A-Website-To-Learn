#ifndef RING_H
#define RING_H

#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>

/*
 * Single-producer / single-consumer byte ring buffer, like the RX buffer between
 * a UART interrupt handler (producer) and a reader thread (consumer).
 *
 * head and tail are free-running counters: they only ever increase and are allowed
 * to wrap around 2^32. The slot of index i is buf[i & mask]. Because size is a
 * power of two, head - tail is the number of stored bytes even after wrap-around,
 * and all `size` slots are usable (no "one empty slot" trick needed).
 *
 * Only the producer writes head; only the consumer writes tail.
 */
struct ring {
	uint8_t *buf;
	uint32_t size; /* power of two */
	uint32_t mask; /* size - 1 */
	_Atomic uint32_t head; /* next index to write */
	_Atomic uint32_t tail; /* next index to read */
};

/* 0 on success, -EINVAL if size is 0, not a power of two, or above 2^31. */
int ring_init(struct ring *r, uint8_t *storage, uint32_t size);

/* Test hook: start both counters at `start` (e.g. just below UINT32_MAX). Empty ring only. */
void ring_reset_to(struct ring *r, uint32_t start);

uint32_t ring_count(struct ring *r); /* bytes stored */
uint32_t ring_space(struct ring *r); /* bytes free */

bool ring_put(struct ring *r, uint8_t b);  /* producer: false if full  */
bool ring_get(struct ring *r, uint8_t *b); /* consumer: false if empty */

/* Bulk versions: move up to n bytes, return how many were moved. */
uint32_t ring_write(struct ring *r, const uint8_t *src, uint32_t n);
uint32_t ring_read(struct ring *r, uint8_t *dst, uint32_t n);

#endif
