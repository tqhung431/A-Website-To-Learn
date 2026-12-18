//! Lab 8.1: the bit tricks behind register code. You edit src/bits.rs.
//!
//! Kernel equivalents: GENMASK(), FIELD_GET(), FIELD_PREP() in <linux/bitfield.h>,
//! hweight32(), __ffs()/ffs(), fls(), roundup_pow_of_two(), swab32().
//! Rust has most of them as methods on u32 (count_ones, trailing_zeros, leading_zeros,
//! next_power_of_two, is_power_of_two, swap_bytes): the tests use those as the
//! reference, so write yours with shifts and masks only.
//!
//! Everything is a `const fn`: the same code can run at compile time (in a `const`)
//! and in a driver at run time.

/// BCM2711 (Raspberry Pi 4) GPIO function select: GPFSEL0..5, ten pins per register,
/// three bits per pin. Pin p lives in gpfsel[p / 10], bits 3*(p%10)+2 .. 3*(p%10).
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
#[repr(u32)]
pub enum GpioFunc {
    In = 0,
    Out = 1,
    Alt0 = 4,
    Alt1 = 5,
    Alt2 = 6,
    Alt3 = 7,
    Alt4 = 3,
    Alt5 = 2,
}

impl GpioFunc {
    /// Given: the function for a 3-bit field value (every value 0..=7 is one).
    pub const fn from_bits(v: u32) -> GpioFunc {
        match v & 7 {
            0 => GpioFunc::In,
            1 => GpioFunc::Out,
            2 => GpioFunc::Alt5,
            3 => GpioFunc::Alt4,
            4 => GpioFunc::Alt0,
            5 => GpioFunc::Alt1,
            6 => GpioFunc::Alt2,
            _ => GpioFunc::Alt3,
        }
    }
}

#[cfg(not(feature = "sol"))]
#[allow(unused_variables, unused_imports, unused_mut, dead_code)]
mod bits;
#[cfg(feature = "sol")]
#[path = "../solution/bits.rs"]
mod bits;

pub use bits::*;
