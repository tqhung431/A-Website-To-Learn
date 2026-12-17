#include "bits.h"

/*
 * TODO (Lab 8.1). Shifts and masks only, no __builtin_*.
 *
 * genmask32:   ~0 shifted right keeps the low bits, ~0 shifted left keeps the high
 *              bits; AND them. Watch out: shifting a 32-bit value by 32 is undefined.
 * field_get:   (reg & mask) >> (index of the lowest bit of mask).
 * field_prep:  (val << that index) & mask.
 * reg_update:  clear the field, OR in the new value.
 * popcount32:  x & (x - 1) clears the lowest set bit (or add bits in parallel).
 * ffs32/fls32: binary search on halves: 16, 8, 4, 2, 1 bits.
 * roundup_pow2: x - 1, copy the highest bit into all lower bits, add 1.
 * bswap32:     move each byte with a shift and a mask.
 * gpio_*:      pin p -> gpfsel[p / 10], field of 3 bits at 3 * (p % 10).
 */

uint32_t genmask32(unsigned h, unsigned l) { (void)h; (void)l; return 0; }
uint32_t field_get(uint32_t mask, uint32_t reg) { (void)mask; (void)reg; return 0; }
uint32_t field_prep(uint32_t mask, uint32_t val) { (void)mask; (void)val; return 0; }
uint32_t reg_update(uint32_t reg, uint32_t mask, uint32_t val) { (void)mask; (void)val; return reg; }
unsigned popcount32(uint32_t x) { (void)x; return 0; }
unsigned ffs32(uint32_t x) { (void)x; return 0; }
unsigned fls32(uint32_t x) { (void)x; return 0; }
bool is_pow2(uint32_t x) { (void)x; return false; }
uint32_t roundup_pow2(uint32_t x) { return x; }
uint32_t bswap32(uint32_t x) { return x; }

void gpio_set_function(uint32_t *gpfsel, unsigned pin, enum gpio_func func)
{
	(void)gpfsel;
	(void)pin;
	(void)func;
}

enum gpio_func gpio_get_function(const uint32_t *gpfsel, unsigned pin)
{
	(void)gpfsel;
	(void)pin;
	return GPIO_IN;
}
