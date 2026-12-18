//! Built at compile time: until every function used here works, this file does not even
//! compile. Work on the others first with: cargo test --test test_bits
use dsa_bits_register::*;

/// The point of const fn: the same code builds a register value at compile time.
#[test]
fn works_in_const_context() {
    const LCR_H: u32 = reg_update(0x10, genmask32(6, 5), 3); // FIFO on, 8 data bits
    const PIN_14: GpioFunc = gpio_get_function(&[0, 0x0002_4000, 0, 0, 0, 0], 14);
    assert_eq!(LCR_H, 0x70);
    assert_eq!(PIN_14, GpioFunc::Alt0);
}
