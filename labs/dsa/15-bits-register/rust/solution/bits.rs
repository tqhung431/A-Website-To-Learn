use crate::GpioFunc;

/// Bits h..l set, everything else clear. 0 <= l <= h <= 31. genmask32(31, 0) == 0xffffffff.
pub const fn genmask32(h: u32, l: u32) -> u32 {
    // Never shift by 32: that panics in a debug build (and is UB in C).
    (!0u32 >> (31 - h)) & (!0u32 << l)
}

/// (reg & mask) shifted down. mask is non-zero and contiguous (made by genmask32).
pub const fn field_get(mask: u32, reg: u32) -> u32 {
    (reg & mask) >> (ffs32(mask) - 1)
}

/// val shifted up into mask; bits that do not fit are dropped.
pub const fn field_prep(mask: u32, val: u32) -> u32 {
    // wrapping_shl: val may be wide, the high bits fall off on purpose.
    val.wrapping_shl(ffs32(mask) - 1) & mask
}

/// Read-modify-write: replace the field under mask with val, keep every other bit.
pub const fn reg_update(reg: u32, mask: u32, val: u32) -> u32 {
    (reg & !mask) | field_prep(mask, val)
}

/// Number of set bits.
pub const fn popcount32(mut x: u32) -> u32 {
    let mut n = 0;
    while x != 0 {
        x &= x - 1; // clears the lowest set bit
        n += 1;
    }
    n
}

/// 1-based index of the lowest set bit, 0 if x == 0.
pub const fn ffs32(mut x: u32) -> u32 {
    if x == 0 {
        return 0;
    }
    let mut r = 1;
    if x & 0xffff == 0 {
        x >>= 16;
        r += 16;
    }
    if x & 0xff == 0 {
        x >>= 8;
        r += 8;
    }
    if x & 0xf == 0 {
        x >>= 4;
        r += 4;
    }
    if x & 0x3 == 0 {
        x >>= 2;
        r += 2;
    }
    if x & 0x1 == 0 {
        r += 1;
    }
    r
}

/// 1-based index of the highest set bit, 0 if x == 0.
pub const fn fls32(mut x: u32) -> u32 {
    if x == 0 {
        return 0;
    }
    let mut r = 32;
    if x & 0xffff_0000 == 0 {
        x <<= 16;
        r -= 16;
    }
    if x & 0xff00_0000 == 0 {
        x <<= 8;
        r -= 8;
    }
    if x & 0xf000_0000 == 0 {
        x <<= 4;
        r -= 4;
    }
    if x & 0xc000_0000 == 0 {
        x <<= 2;
        r -= 2;
    }
    if x & 0x8000_0000 == 0 {
        r -= 1;
    }
    r
}

/// Exactly one bit set.
pub const fn is_pow2(x: u32) -> bool {
    x != 0 && x & (x - 1) == 0
}

/// Smallest power of two >= x; 1 <= x <= 2^31.
pub const fn roundup_pow2(x: u32) -> u32 {
    let mut v = x - 1;
    v |= v >> 1; // copy the highest bit into every lower bit
    v |= v >> 2;
    v |= v >> 4;
    v |= v >> 8;
    v |= v >> 16;
    v + 1
}

/// 0x11223344 -> 0x44332211.
pub const fn bswap32(x: u32) -> u32 {
    (x >> 24) | ((x >> 8) & 0xff00) | ((x << 8) & 0x00ff_0000) | (x << 24)
}

pub const fn gpio_set_function(gpfsel: &mut [u32; 6], pin: u32, func: GpioFunc) {
    let shift = 3 * (pin % 10);
    let r = (pin / 10) as usize;
    gpfsel[r] = reg_update(gpfsel[r], genmask32(shift + 2, shift), func as u32);
}

pub const fn gpio_get_function(gpfsel: &[u32; 6], pin: u32) -> GpioFunc {
    let shift = 3 * (pin % 10);
    GpioFunc::from_bits(field_get(genmask32(shift + 2, shift), gpfsel[(pin / 10) as usize]))
}
