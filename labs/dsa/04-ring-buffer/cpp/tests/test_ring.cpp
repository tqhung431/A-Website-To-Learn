#include <array>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <thread>

#include "check.h"
#include "ring.hpp"

using u8 = std::uint8_t;

TEST(constructor_rejects_bad_sizes)
{
	std::array<u8, 8> s;

	CHECK_THROWS(Ring(lab::span(s).first(0)), std::invalid_argument);
	CHECK_THROWS(Ring(lab::span(s).first(6)), std::invalid_argument);
	Ring r(s);
	CHECK_EQ(r.mask(), 7);
}

TEST(fifo_full_and_empty)
{
	std::array<u8, 4> s;
	Ring r(s);

	CHECK(!r.get());
	CHECK_EQ(r.count(), 0);
	CHECK_EQ(r.space(), 4);
	for (u8 i = 1; i <= 4; i++)
		CHECK(r.put(i));
	CHECK(!r.put(5)); // all 4 slots usable, then full
	CHECK_EQ(r.count(), 4);
	CHECK_EQ(r.space(), 0);
	for (u8 i = 1; i <= 4; i++)
		CHECK(r.get() == i);
	CHECK(!r.get());
}

TEST(counters_wrap_around_2_pow_32)
{
	std::array<u8, 8> s;
	Ring r(s);

	r.reset_to(std::numeric_limits<std::uint32_t>::max() - 2); // head will pass UINT32_MAX -> 0
	for (u8 i = 0; i < 8; i++)
		CHECK(r.put((u8)(100 + i)));
	CHECK(!r.put(0));
	CHECK_EQ(r.count(), 8);
	for (u8 i = 0; i < 8; i++)
		CHECK(r.get() == 100 + i);
	CHECK_EQ(r.count(), 0);
}

TEST(bulk_write_read_wraps_inside_buffer)
{
	std::array<u8, 8> s;
	std::array<u8, 16> out{};
	const u8 msg[] = "ABCDEFGHIJ";
	Ring r(s);

	CHECK_EQ(r.write({ msg, 5 }), 5);         // ABCDE
	CHECK_EQ(r.read({ out.data(), 3 }), 3);   // take ABC, offset now 3
	CHECK(std::memcmp(out.data(), "ABC", 3) == 0);
	CHECK_EQ(r.write({ msg + 5, 10 }), 6);    // only 6 fit: FGHIJ\0 wraps to the front
	CHECK_EQ(r.count(), 8);
	out.fill(0);
	CHECK_EQ(r.read(out), 8);
	CHECK(std::memcmp(out.data(), "DEFGHIJ", 8) == 0); // includes the '\0' from msg
	CHECK_EQ(r.read({ out.data(), 1 }), 0);
}

// ---- Two threads: a producer (think: UART ISR) and a consumer ----

static constexpr std::uint32_t total = 1 << 20;

static u8 pattern(std::uint32_t i)
{
	return (u8)(i * 31u + (i >> 8));
}

TEST(spsc_two_threads_lose_nothing)
{
	static std::array<u8, 256> storage;
	std::array<u8, 64> buf{};
	std::uint32_t got = 0, bad = 0;
	long spins = 0;
	std::atomic<bool> stop = false; // set if the consumer gives up, so the producer exits

	{ // Do not start threads on top of a ring that fails the single-thread basics.
		Ring probe(storage);
		if (!probe.put(7) || probe.get() != 7 || probe.write({ buf.data(), 3 }) != 3 ||
		    probe.read({ buf.data(), 3 }) != 3) {
			CHECK(!"single-thread put/get/write/read must work first");
			return;
		}
	}
	Ring r(storage);
	std::thread producer([&] {
		for (std::uint32_t i = 0; i < total && !stop.load();) {
			std::array<u8, 37> chunk;
			std::uint32_t n = std::min<std::uint32_t>(total - i, chunk.size());

			for (std::uint32_t k = 0; k < n; k++)
				chunk[k] = pattern(i + k);
			if (i % 3 == 0) { // mix single-byte and bulk writes
				if (r.put(chunk[0]))
					i++;
			} else {
				i += r.write({ chunk.data(), n });
			}
		}
	});
	while (got < total && spins < 50000000L) {
		std::size_t n = r.read({ buf.data(), (got & 1) ? 1 : buf.size() });

		for (std::size_t k = 0; k < n; k++)
			bad += buf[k] != pattern(got + (std::uint32_t)k);
		got += (std::uint32_t)n;
		spins++;
	}
	stop = true; // no-op if the producer already finished
	producer.join();
	CHECK_EQ(got, total);
	CHECK_EQ(bad, 0);
}

int main()
{
	RUN(constructor_rejects_bad_sizes);
	RUN(fifo_full_and_empty);
	RUN(counters_wrap_around_2_pow_32);
	RUN(bulk_write_read_wraps_inside_buffer);
	RUN(spsc_two_threads_lose_nothing);
	return check_summary();
}
