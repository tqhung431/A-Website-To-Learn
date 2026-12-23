/* Tests for Lab 0.1. Run under ThreadSanitizer by default (make), so a race fails the lab. */
#include <stdlib.h>
#include <string.h>

#include "check.h"
#include "hist.h"
#include "watchdog.h"

static uint64_t rng_state = 0x9E3779B97F4A7C15ull;
static uint8_t next_byte(void)
{
	rng_state ^= rng_state << 13;
	rng_state ^= rng_state >> 7;
	rng_state ^= rng_state << 17;
	return (uint8_t)(rng_state >> 56);
}

static int same(const uint64_t a[HIST_BINS], const uint64_t b[HIST_BINS])
{
	return memcmp(a, b, HIST_BINS * sizeof a[0]) == 0;
}

TEST(slices_cover_every_byte_once)
{
	size_t sizes[] = { 0, 1, 7, 64, 1000 };
	unsigned ks[] = { 1, 2, 3, 8, 64 };

	for (size_t s = 0; s < sizeof sizes / sizeof sizes[0]; s++)
		for (size_t t = 0; t < sizeof ks / sizeof ks[0]; t++) {
			size_t next = 0, b, e;
			for (unsigned i = 0; i < ks[t]; i++) {
				hist_slice(sizes[s], ks[t], i, &b, &e);
				CHECK_EQ(b, next);
				CHECK(e >= b && e - b <= sizes[s] / ks[t] + 1);
				next = e;
			}
			CHECK_EQ(next, sizes[s]);
		}
}

TEST(rejects_bad_thread_counts)
{
	uint8_t d[4] = { 1, 2, 3, 4 };
	uint64_t out[HIST_BINS];

	CHECK_EQ(hist_parallel(d, 4, 0, out), -1);
	CHECK_EQ(hist_parallel(d, 4, HIST_MAX_THREADS + 1, out), -1);
}

TEST(small_inputs)
{
	const uint8_t text[] = "hello, world";
	uint64_t want[HIST_BINS], got[HIST_BINS];

	hist_serial(text, sizeof text - 1, want);
	CHECK_EQ(want['l'], 3);
	for (unsigned t = 1; t <= 16; t++) {
		memset(got, 0xff, sizeof got); /* garbage: hist_parallel must clear it */
		CHECK_EQ(hist_parallel(text, sizeof text - 1, t, got), 0);
		CHECK(same(got, want));
	}
	memset(got, 0xff, sizeof got);
	CHECK_EQ(hist_parallel(text, 0, 4, got), 0); /* empty input: all zero */
	CHECK_EQ(got[0], 0);
	CHECK_EQ(got['h'], 0);
}

/*
 * Every byte equal: all threads hit the same bin, the worst case for a shared counter.
 * With the racy starter, `make race` usually loses a large share of the counts here.
 */
TEST(one_hot_bin_many_threads)
{
	size_t n = 4u << 20;
	uint8_t *d = malloc(n);
	uint64_t got[HIST_BINS];

	memset(d, 'A', n);
	CHECK_EQ(hist_parallel(d, n, 8, got), 0);
	CHECK_EQ(got['A'], n);
	free(d);
}

TEST(random_data_matches_serial)
{
	size_t n = (1u << 20) + 3; /* not a multiple of any thread count */
	uint8_t *d = malloc(n);
	uint64_t want[HIST_BINS], got[HIST_BINS];
	unsigned ts[] = { 1, 2, 3, 4, 7, 16, 64 };

	for (size_t i = 0; i < n; i++)
		d[i] = next_byte();
	hist_serial(d, n, want);
	for (size_t t = 0; t < sizeof ts / sizeof ts[0]; t++) {
		CHECK_EQ(hist_parallel(d, n, ts[t], got), 0);
		CHECK(same(got, want));
	}
	free(d);
}

int main(void)
{
	watchdog(60);
	RUN(slices_cover_every_byte_once);
	RUN(rejects_bad_thread_counts);
	RUN(small_inputs);
	RUN(one_hot_bin_many_threads);
	RUN(random_data_matches_serial);
	return check_summary();
}
