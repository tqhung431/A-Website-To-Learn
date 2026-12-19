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

constexpr unsigned ffs32(std::uint32_t x); // used by field_get/field_prep below

// Bits h..l set, everything else clear. 0 <= l <= h <= 31. genmask32(31, 0) == 0xffffffff.
constexpr std::uint32_t genmask32(unsigned h, unsigned l)
{
	// Not (1u << (h + 1)) - 1: for h == 31 that shifts by 32, which is undefined.
	return (~std::uint32_t{ 0 } >> (31 - h)) & (~std::uint32_t{ 0 } << l);
}

// mask is non-zero and contiguous (made by genmask32).
constexpr std::uint32_t field_get(std::uint32_t mask, std::uint32_t reg) // (reg & mask) shifted down
{
	return (reg & mask) >> (ffs32(mask) - 1);
}

constexpr std::uint32_t field_prep(std::uint32_t mask, std::uint32_t val) // val shifted up into mask
{
	return (val << (ffs32(mask) - 1)) & mask;
}

// Read-modify-write: replace the field under mask with val, keep every other bit.
constexpr std::uint32_t reg_update(std::uint32_t reg, std::uint32_t mask, std::uint32_t val)
{
	return (reg & ~mask) | field_prep(mask, val);
}

constexpr unsigned popcount32(std::uint32_t x) // number of set bits
{
	// Add neighbouring bits in parallel: pairs, nibbles, then sum the bytes.
	x = x - ((x >> 1) & 0x55555555u);
	x = (x & 0x33333333u) + ((x >> 2) & 0x33333333u);
	x = (x + (x >> 4)) & 0x0f0f0f0fu;
	return (x * 0x01010101u) >> 24;
}

constexpr unsigned ffs32(std::uint32_t x) // 1-based index of the lowest set bit, 0 if x == 0
{
	unsigned n = 1;

	if (!x)
		return 0;
	// Binary search: if the low half is empty, the answer is in the high half.
	if (!(x & 0xffffu)) { x >>= 16; n += 16; }
	if (!(x & 0xffu))   { x >>= 8;  n += 8; }
	if (!(x & 0xfu))    { x >>= 4;  n += 4; }
	if (!(x & 0x3u))    { x >>= 2;  n += 2; }
	if (!(x & 0x1u))    {           n += 1; }
	return n;
}

constexpr unsigned fls32(std::uint32_t x) // 1-based index of the highest set bit, 0 if x == 0
{
	unsigned n = 32;

	if (!x)
		return 0;
	if (!(x & 0xffff0000u)) { x <<= 16; n -= 16; }
	if (!(x & 0xff000000u)) { x <<= 8;  n -= 8; }
	if (!(x & 0xf0000000u)) { x <<= 4;  n -= 4; }
	if (!(x & 0xc0000000u)) { x <<= 2;  n -= 2; }
	if (!(x & 0x80000000u)) {           n -= 1; }
	return n;
}

constexpr bool is_pow2(std::uint32_t x) // exactly one bit set
{
	return x && !(x & (x - 1)); // x & (x - 1) clears the lowest set bit
}

constexpr std::uint32_t roundup_pow2(std::uint32_t x) // smallest power of two >= x; 1 <= x <= 2^31
{
	// Smear the highest bit of x - 1 into every lower bit, then add one.
	x--;
	x |= x >> 1;
	x |= x >> 2;
	x |= x >> 4;
	x |= x >> 8;
	x |= x >> 16;
	return x + 1;
}

constexpr std::uint32_t bswap32(std::uint32_t x) // 0x11223344 -> 0x44332211
{
	return (x >> 24) | ((x >> 8) & 0x0000ff00u) | ((x << 8) & 0x00ff0000u) | (x << 24);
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
	unsigned shift = (pin % 10) * 3;

	gpfsel[pin / 10] = reg_update(gpfsel[pin / 10], genmask32(shift + 2, shift),
				      static_cast<std::uint32_t>(func));
}

constexpr GpioFunc gpio_get_function(const Gpfsel &gpfsel, unsigned pin)
{
	unsigned shift = (pin % 10) * 3;

	return static_cast<GpioFunc>(field_get(genmask32(shift + 2, shift), gpfsel[pin / 10]));
}

#endif // BITS_HPP
