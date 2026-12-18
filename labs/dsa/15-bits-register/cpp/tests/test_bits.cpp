#include <array>
#include <bit>
#include <cstdint>
#include <cstring>

#include "bits.hpp"
#include "check.h"

static std::uint32_t rng_state = 12345;

static std::uint32_t rnd()
{
	rng_state ^= rng_state << 13;
	rng_state ^= rng_state >> 17;
	rng_state ^= rng_state << 5;
	return rng_state;
}

// Interesting values: edges plus random numbers with few or many bits set.
static std::uint32_t sample(int i)
{
	static constexpr std::array<std::uint32_t, 11> edge = { 0, 1, 2, 3, 0x80000000u, 0x7fffffffu,
								0xffffffffu, 0x00010000u, 0x0000ffffu,
								0x80000001u, 0x55555555u };

	if (i < (int)edge.size())
		return edge[i];
	switch (i % 3) {
	case 0: return rnd();
	case 1: return rnd() & rnd() & rnd();   // sparse
	default: return rnd() >> (rnd() % 32); // short numbers
	}
}

TEST(genmask_all_ranges)
{
	int bad = 0;

	for (unsigned h = 0; h < 32; h++)
		for (unsigned l = 0; l <= h; l++) {
			std::uint32_t want = 0;

			for (unsigned b = l; b <= h; b++)
				want |= std::uint32_t{ 1 } << b;
			if (genmask32(h, l) != want && bad++ < 3)
				CHECK_EQ(genmask32(h, l), want);
		}
	CHECK_EQ(bad, 0);
	CHECK_EQ(genmask32(31, 0), 0xffffffffu);
	CHECK_EQ(genmask32(6, 5), 0x60);
}

TEST(field_get_and_prep)
{
	// PL011 UARTLCR_H: WLEN is bits 6:5; 0x70 = FIFO on, 8 data bits.
	CHECK_EQ(field_get(0x60, 0x70), 3);
	CHECK_EQ(field_prep(0x60, 2), 0x40);
	CHECK_EQ(field_prep(0x60, 7), 0x60); // too wide: extra bits are dropped
	CHECK_EQ(field_get(0x80000000u, 0xffffffffu), 1);
	CHECK_EQ(field_get(0xffffffffu, 0x12345678u), 0x12345678u);

	int bad = 0;

	for (int i = 0; i < 20000; i++) {
		unsigned l = rnd() % 32, h = l + rnd() % (32 - l);
		std::uint32_t m = genmask32(h, l), reg = rnd(), v = rnd();

		if (field_get(m, reg) != ((reg & m) >> l) || field_prep(m, v) != ((v << l) & m) ||
		    field_get(m, field_prep(m, v)) != (v & (m >> l)))
			bad++;
	}
	CHECK_EQ(bad, 0);
}

TEST(reg_update_keeps_other_bits)
{
	CHECK_EQ(reg_update(0xffffffffu, 0x60, 0), 0xffffff9fu);
	CHECK_EQ(reg_update(0x00000010u, 0x60, 3), 0x70);
	CHECK_EQ(reg_update(0x70, 0x60, 1), 0x30); // old field bits must be cleared
	CHECK_EQ(reg_update(0, 0xffffffffu, 0xdeadbeefu), 0xdeadbeefu);

	int bad = 0;

	for (int i = 0; i < 20000; i++) {
		unsigned l = rnd() % 32, h = l + rnd() % (32 - l);
		std::uint32_t m = genmask32(h, l), reg = rnd(), v = rnd();
		std::uint32_t got = reg_update(reg, m, v);

		if ((got & ~m) != (reg & ~m) || (got & m) != ((v << l) & m))
			bad++;
	}
	CHECK_EQ(bad, 0);
}

TEST(popcount_ffs_fls_match_std_bit)
{
	int bad = 0;

	for (int i = 0; i < 100000; i++) {
		std::uint32_t x = sample(i);
		unsigned pc = (unsigned)std::popcount(x);
		unsigned f = x ? (unsigned)std::countr_zero(x) + 1 : 0;
		unsigned l = (unsigned)std::bit_width(x);

		if (popcount32(x) != pc || ffs32(x) != f || fls32(x) != l) {
			if (bad++ < 3) {
				CHECK_EQ(popcount32(x), pc);
				CHECK_EQ(ffs32(x), f);
				CHECK_EQ(fls32(x), l);
			}
		}
	}
	CHECK_EQ(bad, 0);
	CHECK_EQ(ffs32(0), 0);
	CHECK_EQ(fls32(0), 0);
	CHECK_EQ(fls32(0x80000000u), 32);
}

TEST(powers_of_two)
{
	int bad = 0;

	for (std::uint32_t x = 1; x <= 70000; x++)
		if (roundup_pow2(x) != std::bit_ceil(x) || is_pow2(x) != std::has_single_bit(x))
			bad++;
	CHECK_EQ(bad, 0);
	CHECK(!is_pow2(0));
	CHECK(is_pow2(0x80000000u));
	CHECK(!is_pow2(0xffffffffu));
	CHECK_EQ(roundup_pow2(0x80000000u), 0x80000000u);
	CHECK_EQ(roundup_pow2(0x40000001u), 0x80000000u);
	CHECK_EQ(roundup_pow2(1), 1);
}

TEST(bswap_reads_fdt_header)
{
	// A device tree blob starts with the big-endian magic 0xd00dfeed.
	const unsigned char dtb[4] = { 0xd0, 0x0d, 0xfe, 0xed };
	std::uint32_t raw;

	std::memcpy(&raw, dtb, 4);
	if constexpr (std::endian::native == std::endian::little)
		CHECK_EQ(bswap32(raw), 0xd00dfeedu);
	CHECK_EQ(bswap32(0x11223344u), 0x44332211u);
	CHECK_EQ(bswap32(0x000000ffu), 0xff000000u);

	int bad = 0;

	for (int i = 0; i < 20000; i++) {
		std::uint32_t x = sample(i);

		if (bswap32(x) != __builtin_bswap32(x) || bswap32(bswap32(x)) != x)
			bad++;
	}
	CHECK_EQ(bad, 0);
}

TEST(gpio_uart_pins)
{
	std::array<std::uint32_t, 6> gpfsel{};

	// UART0 on a Pi 4: GPIO14 = TXD0, GPIO15 = RXD0, both ALT0.
	gpio_set_function(gpfsel, 14, GpioFunc::alt0);
	gpio_set_function(gpfsel, 15, GpioFunc::alt0);
	CHECK_EQ(gpfsel[1], 0x00024000u);
	CHECK_EQ(gpfsel[0] | gpfsel[2] | gpfsel[3] | gpfsel[4] | gpfsel[5], 0);
	CHECK(gpio_get_function(gpfsel, 14) == GpioFunc::alt0);

	// Pin 14 was an output, neighbours are busy: only its three bits change.
	gpfsel[1] = (0x3fffffffu & ~genmask32(14, 12)) | (1u << 12);
	gpio_set_function(gpfsel, 14, GpioFunc::alt5);
	CHECK_EQ(gpfsel[1], (0x3fffffffu & ~(7u << 12)) | (2u << 12));

	// Pins 9, 10, 19 and 57 sit at the edges of their registers.
	gpfsel = {};
	gpio_set_function(gpfsel, 9, GpioFunc::alt3);
	gpio_set_function(gpfsel, 10, GpioFunc::out);
	gpio_set_function(gpfsel, 19, GpioFunc::alt4);
	gpio_set_function(gpfsel, 57, GpioFunc::alt2);
	CHECK_EQ(gpfsel[0], 7u << 27);
	CHECK_EQ(gpfsel[1], (3u << 27) | 1u);
	CHECK_EQ(gpfsel[5], 6u << 21);
	CHECK(gpio_get_function(gpfsel, 19) == GpioFunc::alt4);
	CHECK(gpio_get_function(gpfsel, 57) == GpioFunc::alt2);
	CHECK(gpio_get_function(gpfsel, 58) == GpioFunc::in);
}

int main()
{
	RUN(genmask_all_ranges);
	RUN(field_get_and_prep);
	RUN(reg_update_keeps_other_bits);
	RUN(popcount_ffs_fls_match_std_bit);
	RUN(powers_of_two);
	RUN(bswap_reads_fdt_header);
	RUN(gpio_uart_pins);
	return check_summary();
}
