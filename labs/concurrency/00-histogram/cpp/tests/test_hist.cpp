// Tests for Lab 0.1 (C++). Run under ThreadSanitizer by default (make), so a race fails.
#include <cstring>
#include <stdexcept>
#include <vector>

#include "check.h"
#include "hist.hpp"
#include "watchdog.h"

static std::uint64_t rng_state = 0x9E3779B97F4A7C15ull;
static std::uint8_t next_byte()
{
	rng_state ^= rng_state << 13;
	rng_state ^= rng_state >> 7;
	rng_state ^= rng_state << 17;
	return static_cast<std::uint8_t>(rng_state >> 56);
}

TEST(slices_cover_every_byte_once)
{
	for (std::size_t n : { 0, 1, 7, 64, 1000 })
		for (unsigned k : { 1, 2, 3, 8, 64 }) {
			std::size_t next = 0;
			for (unsigned i = 0; i < k; i++) {
				auto [b, e] = hist_slice(n, k, i);
				CHECK_EQ(b, next);
				CHECK(e >= b && e - b <= n / k + 1);
				next = e;
			}
			CHECK_EQ(next, n);
		}
}

TEST(rejects_bad_thread_counts)
{
	std::vector<std::uint8_t> d{ 1, 2, 3, 4 };
	CHECK_THROWS(hist_parallel(d, 0), std::invalid_argument);
	CHECK_THROWS(hist_parallel(d, kMaxThreads + 1), std::invalid_argument);
}

TEST(small_inputs)
{
	const char *s = "hello, world";
	std::vector<std::uint8_t> text(s, s + std::strlen(s));
	Histogram want = hist_serial(text);
	CHECK_EQ(want['l'], 3);
	for (unsigned t = 1; t <= 16; t++)
		CHECK(hist_parallel(text, t) == want);
	Histogram empty = hist_parallel(lab::span<const std::uint8_t>{}, 4);
	CHECK(empty == Histogram{});
}

// Every byte equal: all threads hit the same bin, the worst case for a shared counter.
TEST(one_hot_bin_many_threads)
{
	std::vector<std::uint8_t> d(4u << 20, 'A');
	CHECK_EQ(hist_parallel(d, 8)['A'], d.size());
}

TEST(random_data_matches_serial)
{
	std::vector<std::uint8_t> d((1u << 20) + 3);
	for (auto &b : d)
		b = next_byte();
	Histogram want = hist_serial(d);
	for (unsigned t : { 1, 2, 3, 4, 7, 16, 64 })
		CHECK(hist_parallel(d, t) == want);
}

int main()
{
	watchdog(60);
	RUN(slices_cover_every_byte_once);
	RUN(rejects_bad_thread_counts);
	RUN(small_inputs);
	RUN(one_hot_bin_many_threads);
	RUN(random_data_matches_serial);
	return check_summary();
}
