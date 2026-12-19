// bits.hpp — Lab 8.1: the bit tricks behind register code.
//
// Kernel equivalents: GENMASK(), FIELD_GET(), FIELD_PREP() in <linux/bitfield.h>,
// hweight32(), __ffs()/ffs(), fls(), roundup_pow_of_two(), swab32().
// C++20 has most of them in <bit> (std::popcount, std::countr_zero, std::bit_width,
// std::bit_ceil, std::has_single_bit; std::byteswap in C++23). The labs are C++17, so the
// tests check yours against plain loops; write yours with shifts and masks only.
//
// Everything is constexpr: the same code can run at compile time (static_assert) and
// in a driver at run time.
#ifndef BITS_HPP
#define BITS_HPP

#include <cstdint>
#include <array>

// TODO (Lab 8.1). Shifts and masks only, no <bit> and no __builtin_*.
//
// genmask32:   ~0 shifted right keeps the low bits, ~0 shifted left keeps the high
//              bits; AND them. Watch out: shifting a 32-bit value by 32 is undefined.
// field_get:   (reg & mask) >> (index of the lowest bit of mask).
// field_prep:  (val << that index) & mask.
// reg_update:  clear the field, OR in the new value.
// popcount32:  x & (x - 1) clears the lowest set bit (or add bits in parallel).
// ffs32/fls32: binary search on halves: 16, 8, 4, 2, 1 bits.
// roundup_pow2: x - 1, copy the highest bit into all lower bits, add 1.
// bswap32:     move each byte with a shift and a mask.
// gpio_*:      pin p -> gpfsel[p / 10], field of 3 bits at 3 * (p % 10);
//              static_cast between GpioFunc and std::uint32_t.

constexpr unsigned ffs32(std::uint32_t x); // used by field_get/field_prep below

// Bits h..l set, everything else clear. 0 <= l <= h <= 31. genmask32(31, 0) == 0xffffffff.
constexpr std::uint32_t genmask32(unsigned h, unsigned l)
{
	(void)h;
	(void)l;
	return 0;
}

// mask is non-zero and contiguous (made by genmask32).
constexpr std::uint32_t field_get(std::uint32_t mask, std::uint32_t reg) // (reg & mask) shifted down
{
	(void)mask;
	(void)reg;
	return 0;
}

constexpr std::uint32_t field_prep(std::uint32_t mask, std::uint32_t val) // val shifted up into mask
{
	(void)mask;
	(void)val;
	return 0;
}

// Read-modify-write: replace the field under mask with val, keep every other bit.
constexpr std::uint32_t reg_update(std::uint32_t reg, std::uint32_t mask, std::uint32_t val)
{
	(void)mask;
	(void)val;
	return reg;
}

constexpr unsigned popcount32(std::uint32_t x) // number of set bits
{
	(void)x;
	return 0;
}

constexpr unsigned ffs32(std::uint32_t x) // 1-based index of the lowest set bit, 0 if x == 0
{
	(void)x;
	return 0;
}

constexpr unsigned fls32(std::uint32_t x) // 1-based index of the highest set bit, 0 if x == 0
{
	(void)x;
	return 0;
}

constexpr bool is_pow2(std::uint32_t x) // exactly one bit set
{
	(void)x;
	return false;
}

constexpr std::uint32_t roundup_pow2(std::uint32_t x) // smallest power of two >= x; 1 <= x <= 2^31
{
	return x;
}

constexpr std::uint32_t bswap32(std::uint32_t x) // 0x11223344 -> 0x44332211
{
	return x;
}

// BCM2711 (Raspberry Pi 4) GPIO function select: GPFSEL0..5, ten pins per register,
// three bits per pin. Pin p lives in gpfsel[p / 10], bits 3*(p%10)+2 .. 3*(p%10).
enum class GpioFunc : std::uint32_t {
	in = 0, out = 1,
	alt0 = 4, alt1 = 5, alt2 = 6, alt3 = 7, alt4 = 3, alt5 = 2,
};

using Gpfsel = std::array<std::uint32_t, 6>; // GPFSEL0..5

constexpr void gpio_set_function(Gpfsel &gpfsel, unsigned pin, GpioFunc func)
{
	(void)gpfsel;
	(void)pin;
	(void)func;
}

constexpr GpioFunc gpio_get_function(const Gpfsel &gpfsel, unsigned pin)
{
	(void)gpfsel;
	(void)pin;
	return GpioFunc::in;
}

#endif // BITS_HPP
