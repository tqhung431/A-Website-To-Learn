#include <stdint.h>
#include <string.h>

#include "bits.h"
#include "check.h"

static uint32_t rng_state = 12345;

static uint32_t rnd(void)
{
	rng_state ^= rng_state << 13;
	rng_state ^= rng_state >> 17;
	rng_state ^= rng_state << 5;
	return rng_state;
}

/* Interesting values: edges plus random numbers with few or many bits set. */
static uint32_t sample(int i)
{
	static const uint32_t edge[] = { 0, 1, 2, 3, 0x80000000u, 0x7fffffffu, 0xffffffffu,
					 0x00010000u, 0x0000ffffu, 0x80000001u, 0x55555555u };

	if (i < (int)(sizeof(edge) / sizeof(edge[0])))
		return edge[i];
	switch (i % 3) {
	case 0: return rnd();
	case 1: return rnd() & rnd() & rnd();     /* sparse */
	default: return rnd() >> (rnd() % 32);   /* short numbers */
	}
}

TEST(genmask_all_ranges)
{
	int bad = 0;

	for (unsigned h = 0; h < 32; h++)
		for (unsigned l = 0; l <= h; l++) {
			uint32_t want = 0;

			for (unsigned b = l; b <= h; b++)
				want |= UINT32_C(1) << b;
			if (genmask32(h, l) != want && bad++ < 3)
				CHECK_EQ(genmask32(h, l), want);
		}
	CHECK_EQ(bad, 0);
	CHECK_EQ(genmask32(31, 0), 0xffffffffu);
	CHECK_EQ(genmask32(6, 5), 0x60);
}

TEST(field_get_and_prep)
{
	/* PL011 UARTLCR_H: WLEN is bits 6:5; 0x70 = FIFO on, 8 data bits. */
	CHECK_EQ(field_get(0x60, 0x70), 3);
	CHECK_EQ(field_prep(0x60, 2), 0x40);
	CHECK_EQ(field_prep(0x60, 7), 0x60); /* too wide: extra bits are dropped */
	CHECK_EQ(field_get(0x80000000u, 0xffffffffu), 1);
	CHECK_EQ(field_get(0xffffffffu, 0x12345678u), 0x12345678u);

	int bad = 0;

	for (int i = 0; i < 20000; i++) {
		unsigned l = rnd() % 32, h = l + rnd() % (32 - l);
		uint32_t m = genmask32(h, l), reg = rnd(), v = rnd();
		uint32_t width_mask = m >> l;

		if (field_get(m, reg) != ((reg & m) >> l) || field_prep(m, v) != ((v << l) & m) ||
		    field_get(m, field_prep(m, v)) != (v & width_mask))
			bad++;
	}
	CHECK_EQ(bad, 0);
}

TEST(reg_update_keeps_other_bits)
{
	CHECK_EQ(reg_update(0xffffffffu, 0x60, 0), 0xffffff9fu);
	CHECK_EQ(reg_update(0x00000010u, 0x60, 3), 0x70);
	CHECK_EQ(reg_update(0x70, 0x60, 1), 0x30); /* old field bits must be cleared */
	CHECK_EQ(reg_update(0, 0xffffffffu, 0xdeadbeefu), 0xdeadbeefu);

	int bad = 0;

	for (int i = 0; i < 20000; i++) {
		unsigned l = rnd() % 32, h = l + rnd() % (32 - l);
		uint32_t m = genmask32(h, l), reg = rnd(), v = rnd();
		uint32_t got = reg_update(reg, m, v);

		if ((got & ~m) != (reg & ~m) || (got & m) != ((v << l) & m))
			bad++;
	}
	CHECK_EQ(bad, 0);
}

TEST(popcount_ffs_fls_match_builtins)
{
	int bad = 0;

	for (int i = 0; i < 100000; i++) {
		uint32_t x = sample(i);
		unsigned pc = (unsigned)__builtin_popcount(x);
		unsigned f = (unsigned)__builtin_ffs((int)x);
		unsigned l = x ? 32 - (unsigned)__builtin_clz(x) : 0;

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

	for (uint32_t x = 1; x <= 70000; x++) {
		uint32_t want = 1;

		while (want < x)
			want <<= 1;
		if (roundup_pow2(x) != want || is_pow2(x) != (want == x))
			bad++;
	}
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
	/* A device tree blob starts with the big-endian magic 0xd00dfeed. */
	const unsigned char dtb[4] = { 0xd0, 0x0d, 0xfe, 0xed };
	uint32_t raw;

	memcpy(&raw, dtb, 4);
	CHECK_EQ(bswap32(raw) == 0xd00dfeedu || raw == 0xd00dfeedu, 1);
	CHECK_EQ(bswap32(0x11223344u), 0x44332211u);
	CHECK_EQ(bswap32(0x000000ffu), 0xff000000u);

	int bad = 0;

	for (int i = 0; i < 20000; i++) {
		uint32_t x = sample(i);

		if (bswap32(x) != __builtin_bswap32(x) || bswap32(bswap32(x)) != x)
			bad++;
	}
	CHECK_EQ(bad, 0);
}

TEST(gpio_uart_pins)
{
	uint32_t gpfsel[6] = { 0 };

	/* UART0 on a Pi 4: GPIO14 = TXD0, GPIO15 = RXD0, both ALT0. */
	gpio_set_function(gpfsel, 14, GPIO_ALT0);
	gpio_set_function(gpfsel, 15, GPIO_ALT0);
	CHECK_EQ(gpfsel[1], 0x00024000u);
	CHECK_EQ(gpfsel[0] | gpfsel[2] | gpfsel[3] | gpfsel[4] | gpfsel[5], 0);
	CHECK_EQ(gpio_get_function(gpfsel, 14), GPIO_ALT0);

	/* Pin 14 was an output, neighbours are busy: only its three bits change. */
	gpfsel[1] = 0x3fffffffu & ~genmask32(14, 12);
	gpfsel[1] |= field_prep(genmask32(14, 12), GPIO_OUT);
	gpio_set_function(gpfsel, 14, GPIO_ALT5);
	CHECK_EQ(gpfsel[1], (0x3fffffffu & ~genmask32(14, 12)) | (GPIO_ALT5 << 12));

	/* Pins 9, 10, 19 and 57 sit at the edges of their registers. */
	memset(gpfsel, 0, sizeof(gpfsel));
	gpio_set_function(gpfsel, 9, GPIO_ALT3);
	gpio_set_function(gpfsel, 10, GPIO_OUT);
	gpio_set_function(gpfsel, 19, GPIO_ALT4);
	gpio_set_function(gpfsel, 57, GPIO_ALT2);
	CHECK_EQ(gpfsel[0], 7u << 27);
	CHECK_EQ(gpfsel[1], (3u << 27) | 1u);
	CHECK_EQ(gpfsel[5], 6u << 21);
	CHECK_EQ(gpio_get_function(gpfsel, 19), GPIO_ALT4);
	CHECK_EQ(gpio_get_function(gpfsel, 57), GPIO_ALT2);
	CHECK_EQ(gpio_get_function(gpfsel, 58), GPIO_IN);
}

int main(void)
{
	RUN(genmask_all_ranges);
	RUN(field_get_and_prep);
	RUN(reg_update_keeps_other_bits);
	RUN(popcount_ffs_fls_match_builtins);
	RUN(powers_of_two);
	RUN(bswap_reads_fdt_header);
	RUN(gpio_uart_pins);
	return check_summary();
}
