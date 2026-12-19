"""Lab 8.1: the bit tricks behind register code. Reference solution."""
from gpio import U32, GpioFunc


def genmask32(h, l):
    return (U32 >> (31 - h)) & (U32 << l) & U32


def field_get(mask, reg):
    return (reg & mask) >> (ffs32(mask) - 1)


def field_prep(mask, val):
    return (val << (ffs32(mask) - 1)) & mask  # & mask also cuts it back to 32 bits


def reg_update(reg, mask, val):
    return (reg & ~mask & U32) | field_prep(mask, val)


def popcount32(x):
    n = 0
    while x:
        x &= x - 1  # clears the lowest set bit
        n += 1
    return n


def ffs32(x):
    if x == 0:
        return 0
    r = 1
    for width, m in ((16, 0xFFFF), (8, 0xFF), (4, 0xF), (2, 0x3), (1, 0x1)):
        if x & m == 0:  # the low half is empty: the bit is in the high half
            x >>= width
            r += width
    return r


def fls32(x):
    if x == 0:
        return 0
    r = 32
    for width, m in ((16, 0xFFFF0000), (8, 0xFF000000), (4, 0xF0000000), (2, 0xC0000000), (1, 0x80000000)):
        if x & m == 0:  # the high part is empty: shift it in
            x = (x << width) & U32
            r -= width
    return r


def is_pow2(x):
    return x != 0 and x & (x - 1) == 0


def roundup_pow2(x):
    v = x - 1
    for s in (1, 2, 4, 8, 16):
        v |= v >> s  # copy the highest bit into every lower bit
    return v + 1


def bswap32(x):
    return (x >> 24) | ((x >> 8) & 0xFF00) | ((x << 8) & 0x00FF_0000) | ((x << 24) & 0xFF00_0000)


def gpio_set_function(gpfsel, pin, func):
    shift = 3 * (pin % 10)
    r = pin // 10
    gpfsel[r] = reg_update(gpfsel[r], genmask32(shift + 2, shift), int(func))


def gpio_get_function(gpfsel, pin):
    shift = 3 * (pin % 10)
    return GpioFunc(field_get(genmask32(shift + 2, shift), gpfsel[pin // 10]))
