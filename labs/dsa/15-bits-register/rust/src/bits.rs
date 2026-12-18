use crate::GpioFunc;

// TODO (Lab 8.1). Shifts and masks only: no count_ones(), trailing_zeros(),
// leading_zeros(), next_power_of_two(), swap_bytes() and friends.
//
// genmask32:    !0 shifted right keeps the low bits, !0 shifted left keeps the high
//               bits; AND them. Watch out: shifting a u32 by 32 panics in a debug build.
// field_get:    (reg & mask) >> (index of the lowest bit of mask).
// field_prep:   (val << that index) & mask. val may be too wide: use val.wrapping_shl()
//               or mask val first, or the shift overflow check panics.
// reg_update:   clear the field, OR in the new value.
// popcount32:   x & (x - 1) clears the lowest set bit (or add bits in parallel).
// ffs32/fls32:  binary search on halves: 16, 8, 4, 2, 1 bits.
// roundup_pow2: x - 1, copy the highest bit into all lower bits, add 1.
// bswap32:      move each byte with a shift and a mask.
// gpio_*:       pin p -> gpfsel[p / 10], field of 3 bits at 3 * (p % 10);
//               `func as u32` one way, GpioFunc::from_bits() the other.
//
// const fn has a few limits: no `for` loops (use `while`) and no trait methods.

/// Bits h..l set, everything else clear. 0 <= l <= h <= 31. genmask32(31, 0) == 0xffffffff.
pub const fn genmask32(h: u32, l: u32) -> u32 {
    todo!()
}

/// (reg & mask) shifted down. mask is non-zero and contiguous (made by genmask32).
pub const fn field_get(mask: u32, reg: u32) -> u32 {
    todo!()
}

/// val shifted up into mask; bits that do not fit are dropped.
pub const fn field_prep(mask: u32, val: u32) -> u32 {
    todo!()
}

/// Read-modify-write: replace the field under mask with val, keep every other bit.
pub const fn reg_update(reg: u32, mask: u32, val: u32) -> u32 {
    todo!()
}

/// Number of set bits.
pub const fn popcount32(x: u32) -> u32 {
    todo!()
}

/// 1-based index of the lowest set bit, 0 if x == 0.
pub const fn ffs32(x: u32) -> u32 {
    todo!()
}

/// 1-based index of the highest set bit, 0 if x == 0.
pub const fn fls32(x: u32) -> u32 {
    todo!()
}

/// Exactly one bit set.
pub const fn is_pow2(x: u32) -> bool {
    todo!()
}

/// Smallest power of two >= x; 1 <= x <= 2^31.
pub const fn roundup_pow2(x: u32) -> u32 {
    todo!()
}

/// 0x11223344 -> 0x44332211.
pub const fn bswap32(x: u32) -> u32 {
    todo!()
}

pub const fn gpio_set_function(gpfsel: &mut [u32; 6], pin: u32, func: GpioFunc) {
    todo!()
}

pub const fn gpio_get_function(gpfsel: &[u32; 6], pin: u32) -> GpioFunc {
    todo!()
}
