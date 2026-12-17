#include <errno.h>
#include <pthread.h>
#include <stdint.h>
#include <string.h>

#include "check.h"
#include "ring.h"

TEST(init_rejects_bad_sizes)
{
	struct ring r;
	uint8_t s[8];

	CHECK_EQ(ring_init(&r, s, 0), -EINVAL);
	CHECK_EQ(ring_init(&r, s, 6), -EINVAL);
	CHECK_EQ(ring_init(&r, s, 8), 0);
	CHECK_EQ(r.mask, 7);
}

TEST(fifo_full_and_empty)
{
	struct ring r;
	uint8_t s[4], b = 0;

	ring_init(&r, s, sizeof(s));
	CHECK(!ring_get(&r, &b));
	CHECK_EQ(ring_count(&r), 0);
	CHECK_EQ(ring_space(&r), 4);
	for (uint8_t i = 1; i <= 4; i++)
		CHECK(ring_put(&r, i));
	CHECK(!ring_put(&r, 5)); /* all 4 slots usable, then full */
	CHECK_EQ(ring_count(&r), 4);
	CHECK_EQ(ring_space(&r), 0);
	for (uint8_t i = 1; i <= 4; i++) {
		CHECK(ring_get(&r, &b));
		CHECK_EQ(b, i);
	}
	CHECK(!ring_get(&r, &b));
}

TEST(counters_wrap_around_2_pow_32)
{
	struct ring r;
	uint8_t s[8], b = 0;

	ring_init(&r, s, sizeof(s));
	ring_reset_to(&r, UINT32_MAX - 2); /* head will pass UINT32_MAX -> 0 */
	for (uint8_t i = 0; i < 8; i++)
		CHECK(ring_put(&r, (uint8_t)(100 + i)));
	CHECK(!ring_put(&r, 0));
	CHECK_EQ(ring_count(&r), 8);
	for (uint8_t i = 0; i < 8; i++) {
		CHECK(ring_get(&r, &b));
		CHECK_EQ(b, 100 + i);
	}
	CHECK_EQ(ring_count(&r), 0);
}

TEST(bulk_write_read_wraps_inside_buffer)
{
	struct ring r;
	uint8_t s[8], out[16];
	const uint8_t msg[] = "ABCDEFGHIJ";

	ring_init(&r, s, sizeof(s));
	CHECK_EQ(ring_write(&r, msg, 5), 5);     /* ABCDE */
	CHECK_EQ(ring_read(&r, out, 3), 3);      /* take ABC, offset now 3 */
	CHECK(memcmp(out, "ABC", 3) == 0);
	CHECK_EQ(ring_write(&r, msg + 5, 10), 6); /* only 6 fit: FGHIJ\0 wraps to the front */
	CHECK_EQ(ring_count(&r), 8);
	memset(out, 0, sizeof(out));
	CHECK_EQ(ring_read(&r, out, sizeof(out)), 8);
	CHECK(memcmp(out, "DEFGHIJ", 8) == 0); /* includes the '\0' from msg */
	CHECK_EQ(ring_read(&r, out, 1), 0);
}

/* ---- Two threads: a producer (think: UART ISR) and a consumer ---- */

enum { TOTAL = 1 << 20 };

static atomic_bool stop; /* set by the consumer if it gives up, so the producer exits */

static uint8_t pattern(uint32_t i)
{
	return (uint8_t)(i * 31u + (i >> 8));
}

static void *producer(void *arg)
{
	struct ring *r = arg;

	for (uint32_t i = 0; i < TOTAL && !atomic_load(&stop);) {
		uint8_t chunk[37];
		uint32_t n = TOTAL - i < sizeof(chunk) ? TOTAL - i : sizeof(chunk);

		for (uint32_t k = 0; k < n; k++)
			chunk[k] = pattern(i + k);
		if (i % 3 == 0) { /* mix single-byte and bulk writes */
			if (ring_put(r, chunk[0]))
				i++;
		} else {
			i += ring_write(r, chunk, n);
		}
	}
	return NULL;
}

TEST(spsc_two_threads_lose_nothing)
{
	static uint8_t storage[256];
	struct ring r;
	pthread_t t;
	uint32_t got = 0, bad = 0;
	uint8_t buf[64];
	long spins = 0;

	/* Do not start threads on top of a ring that fails the single-thread basics. */
	uint8_t probe = 0;
	ring_init(&r, storage, sizeof(storage));
	if (!ring_put(&r, 7) || !ring_get(&r, &probe) || probe != 7 ||
	    ring_write(&r, buf, 3) != 3 || ring_read(&r, buf, 3) != 3) {
		CHECK(!"single-thread put/get/write/read must work first");
		return;
	}
	ring_init(&r, storage, sizeof(storage));
	atomic_store(&stop, false);
	CHECK_EQ(pthread_create(&t, NULL, producer, &r), 0);
	while (got < TOTAL && spins < 50000000L) {
		uint32_t n = ring_read(&r, buf, (got & 1) ? 1 : sizeof(buf));

		for (uint32_t k = 0; k < n; k++)
			bad += buf[k] != pattern(got + k);
		got += n;
		spins++;
	}
	atomic_store(&stop, true); /* no-op if the producer already finished */
	pthread_join(t, NULL);
	CHECK_EQ(got, TOTAL);
	CHECK_EQ(bad, 0);
}

int main(void)
{
	RUN(init_rejects_bad_sizes);
	RUN(fifo_full_and_empty);
	RUN(counters_wrap_around_2_pow_32);
	RUN(bulk_write_read_wraps_inside_buffer);
	RUN(spsc_two_threads_lose_nothing);
	return check_summary();
}
