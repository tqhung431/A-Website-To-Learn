#include "bits.h"

uint32_t genmask32(unsigned h, unsigned l)
{
	/* Not (1u << (h + 1)) - 1: for h == 31 that shifts by 32, which is undefined. */
	return (~UINT32_C(0) >> (31 - h)) & (~UINT32_C(0) << l);
}

uint32_t field_get(uint32_t mask, uint32_t reg)
{
	return (reg & mask) >> (ffs32(mask) - 1);
}

uint32_t field_prep(uint32_t mask, uint32_t val)
{
	return (val << (ffs32(mask) - 1)) & mask;
}

uint32_t reg_update(uint32_t reg, uint32_t mask, uint32_t val)
{
	return (reg & ~mask) | field_prep(mask, val);
}

unsigned popcount32(uint32_t x)
{
	/* Add neighbouring bits in parallel: pairs, nibbles, then sum the bytes. */
	x = x - ((x >> 1) & 0x55555555u);
	x = (x & 0x33333333u) + ((x >> 2) & 0x33333333u);
	x = (x + (x >> 4)) & 0x0f0f0f0fu;
	return (x * 0x01010101u) >> 24;
}

unsigned ffs32(uint32_t x)
{
	unsigned n = 1;

	if (!x)
		return 0;
	/* Binary search: if the low half is empty, the answer is in the high half. */
	if (!(x & 0xffffu)) { x >>= 16; n += 16; }
	if (!(x & 0xffu))   { x >>= 8;  n += 8; }
	if (!(x & 0xfu))    { x >>= 4;  n += 4; }
	if (!(x & 0x3u))    { x >>= 2;  n += 2; }
	if (!(x & 0x1u))    {           n += 1; }
	return n;
}

unsigned fls32(uint32_t x)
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

bool is_pow2(uint32_t x)
{
	return x && !(x & (x - 1)); /* x & (x - 1) clears the lowest set bit */
}

uint32_t roundup_pow2(uint32_t x)
{
	/* Smear the highest bit of x - 1 into every lower bit, then add one. */
	x--;
	x |= x >> 1;
	x |= x >> 2;
	x |= x >> 4;
	x |= x >> 8;
	x |= x >> 16;
	return x + 1;
}

uint32_t bswap32(uint32_t x)
{
	return (x >> 24) | ((x >> 8) & 0x0000ff00u) | ((x << 8) & 0x00ff0000u) | (x << 24);
}

void gpio_set_function(uint32_t *gpfsel, unsigned pin, enum gpio_func func)
{
	unsigned shift = (pin % 10) * 3;

	gpfsel[pin / 10] = reg_update(gpfsel[pin / 10], genmask32(shift + 2, shift), func);
}

enum gpio_func gpio_get_function(const uint32_t *gpfsel, unsigned pin)
{
	unsigned shift = (pin % 10) * 3;

	return (enum gpio_func)field_get(genmask32(shift + 2, shift), gpfsel[pin / 10]);
}
