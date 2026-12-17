/*
 * bits.h — Lab 8.1: the bit tricks behind register code.
 *
 * Kernel equivalents: GENMASK(), FIELD_GET(), FIELD_PREP() in <linux/bitfield.h>,
 * hweight32(), __ffs()/ffs(), fls(), roundup_pow_of_two(), swab32().
 * Write them with shifts and masks only: no __builtin_* (the tests use those as
 * the reference).
 */
#ifndef BITS_H
#define BITS_H

#include <stdbool.h>
#include <stdint.h>

/* Bits h..l set, everything else clear. 0 <= l <= h <= 31. genmask32(31, 0) == 0xffffffff. */
uint32_t genmask32(unsigned h, unsigned l);

/* mask is non-zero and contiguous (made by genmask32). */
uint32_t field_get(uint32_t mask, uint32_t reg);  /* (reg & mask) shifted down to bit 0 */
uint32_t field_prep(uint32_t mask, uint32_t val); /* val shifted up into mask, extra bits dropped */

/* Read-modify-write: replace the field under mask with val, keep every other bit. */
uint32_t reg_update(uint32_t reg, uint32_t mask, uint32_t val);

unsigned popcount32(uint32_t x); /* number of set bits */
unsigned ffs32(uint32_t x);      /* 1-based index of the lowest set bit, 0 if x == 0 */
unsigned fls32(uint32_t x);      /* 1-based index of the highest set bit, 0 if x == 0 */

bool is_pow2(uint32_t x);         /* exactly one bit set */
uint32_t roundup_pow2(uint32_t x); /* smallest power of two >= x; 1 <= x <= 0x80000000 */

uint32_t bswap32(uint32_t x); /* 0x11223344 -> 0x44332211 */

/*
 * BCM2711 (Raspberry Pi 4) GPIO function select: GPFSEL0..5, ten pins per register,
 * three bits per pin. Pin p lives in gpfsel[p / 10], bits 3*(p%10)+2 .. 3*(p%10).
 */
enum gpio_func {
	GPIO_IN = 0, GPIO_OUT = 1,
	GPIO_ALT0 = 4, GPIO_ALT1 = 5, GPIO_ALT2 = 6, GPIO_ALT3 = 7, GPIO_ALT4 = 3, GPIO_ALT5 = 2,
};
void gpio_set_function(uint32_t *gpfsel, unsigned pin, enum gpio_func func);
enum gpio_func gpio_get_function(const uint32_t *gpfsel, unsigned pin);

#endif /* BITS_H */
