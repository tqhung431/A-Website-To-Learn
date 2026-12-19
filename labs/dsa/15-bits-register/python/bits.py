"""Lab 8.1: the bit tricks behind register code.

Kernel equivalents: GENMASK(), FIELD_GET(), FIELD_PREP() in <linux/bitfield.h>,
hweight32(), __ffs()/ffs(), fls(), roundup_pow_of_two(), swab32().

A Python int has no width: ~0 is -1, and 1 << 40 is just a bigger number. A register is
32 bits, so every result must be cut back with & U32 (0xffffffff) where it could grow or
go negative. That is the one thing C's uint32_t does for you, and the first bug to look
for when Python code talks to hardware.
"""
from gpio import U32, GpioFunc  # noqa: F401  (you will need them)

# TODO (Lab 8.1). Shifts, masks and loops only: no int.bit_count(), int.bit_length(),
# int.to_bytes(), bin() or format() tricks; the tests use those as the reference.
#
# genmask32:    all ones shifted right keeps the low bits, all ones shifted left keeps the
#               high bits; AND them. "All ones" is U32 here, not ~0 (that is -1).
# field_get:    (reg & mask) >> (index of the lowest bit of mask).
# field_prep:   (val << that index) & mask: bits that do not fit are dropped.
# reg_update:   clear the field (reg & ~mask, then & U32), OR in the new value.
# popcount32:   x & (x - 1) clears the lowest set bit (or add bits in parallel).
# ffs32/fls32:  binary search on halves: 16, 8, 4, 2, 1 bits.
# is_pow2:      exactly one bit set.
# roundup_pow2: x - 1, copy the highest bit into all lower bits, add 1.
# bswap32:      move each byte with a shift and a mask.
# gpio_*:       pin p -> gpfsel[p // 10], field of 3 bits at 3 * (p % 10);
#               int(func) one way, GpioFunc(value) the other.


def genmask32(h, l):
    """Bits h..l set, everything else clear. 0 <= l <= h <= 31."""
    raise NotImplementedError("genmask32")


def field_get(mask, reg):
    """(reg & mask) shifted down. mask is non-zero and contiguous (made by genmask32)."""
    raise NotImplementedError("field_get")


def field_prep(mask, val):
    """val shifted up into mask; bits that do not fit are dropped."""
    raise NotImplementedError("field_prep")


def reg_update(reg, mask, val):
    """Read-modify-write: replace the field under mask with val, keep every other bit."""
    raise NotImplementedError("reg_update")


def popcount32(x):
    """Number of set bits."""
    raise NotImplementedError("popcount32")


def ffs32(x):
    """1-based index of the lowest set bit, 0 if x == 0."""
    raise NotImplementedError("ffs32")


def fls32(x):
    """1-based index of the highest set bit, 0 if x == 0."""
    raise NotImplementedError("fls32")


def is_pow2(x):
    raise NotImplementedError("is_pow2")


def roundup_pow2(x):
    """Smallest power of two >= x; 1 <= x <= 2**31."""
    raise NotImplementedError("roundup_pow2")


def bswap32(x):
    """0x11223344 -> 0x44332211."""
    raise NotImplementedError("bswap32")


def gpio_set_function(gpfsel, pin, func):
    """Set pin's function in the list of six GPFSEL register values (in place)."""
    raise NotImplementedError("gpio_set_function")


def gpio_get_function(gpfsel, pin):
    raise NotImplementedError("gpio_get_function")
