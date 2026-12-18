use dsa_bits_register::*;

struct Rnd(u32);

impl Rnd {
    fn next(&mut self) -> u32 {
        self.0 ^= self.0 << 13;
        self.0 ^= self.0 >> 17;
        self.0 ^= self.0 << 5;
        self.0
    }

    /// Interesting values: edges plus random numbers with few or many bits set.
    fn sample(&mut self, i: usize) -> u32 {
        const EDGE: [u32; 11] =
            [0, 1, 2, 3, 0x8000_0000, 0x7fff_ffff, 0xffff_ffff, 0x0001_0000, 0x0000_ffff, 0x8000_0001, 0x5555_5555];
        if i < EDGE.len() {
            return EDGE[i];
        }
        match i % 3 {
            0 => self.next(),
            1 => self.next() & self.next() & self.next(), // sparse
            _ => self.next() >> (self.next() % 32),        // short numbers
        }
    }

    fn field(&mut self) -> (u32, u32) {
        let l = self.next() % 32;
        (self.next() % (32 - l) + l, l)
    }
}

#[test]
fn genmask_all_ranges() {
    for h in 0..32 {
        for l in 0..=h {
            let want = (l..=h).fold(0u32, |m, b| m | 1 << b);
            assert_eq!(genmask32(h, l), want, "genmask32({h}, {l})");
        }
    }
    assert_eq!(genmask32(31, 0), 0xffff_ffff);
    assert_eq!(genmask32(6, 5), 0x60);
}

#[test]
fn field_get_and_prep() {
    // PL011 UARTLCR_H: WLEN is bits 6:5; 0x70 = FIFO on, 8 data bits.
    assert_eq!(field_get(0x60, 0x70), 3);
    assert_eq!(field_prep(0x60, 2), 0x40);
    assert_eq!(field_prep(0x60, 7), 0x60); // too wide: extra bits are dropped
    assert_eq!(field_prep(0x8000_0000, 0xffff_ffff), 0x8000_0000);
    assert_eq!(field_get(0x8000_0000, 0xffff_ffff), 1);
    assert_eq!(field_get(0xffff_ffff, 0x1234_5678), 0x1234_5678);

    let mut r = Rnd(12345);
    for _ in 0..20000 {
        let (h, l) = r.field();
        let (m, reg, v) = (genmask32(h, l), r.next(), r.next());
        assert_eq!(field_get(m, reg), (reg & m) >> l, "mask {m:#x}");
        assert_eq!(field_prep(m, v), (v << l) & m, "mask {m:#x} val {v:#x}");
        assert_eq!(field_get(m, field_prep(m, v)), v & (m >> l));
    }
}

#[test]
fn reg_update_keeps_other_bits() {
    assert_eq!(reg_update(0xffff_ffff, 0x60, 0), 0xffff_ff9f);
    assert_eq!(reg_update(0x10, 0x60, 3), 0x70);
    assert_eq!(reg_update(0x70, 0x60, 1), 0x30); // old field bits must be cleared
    assert_eq!(reg_update(0, 0xffff_ffff, 0xdead_beef), 0xdead_beef);

    let mut r = Rnd(777);
    for _ in 0..20000 {
        let (h, l) = r.field();
        let (m, reg, v) = (genmask32(h, l), r.next(), r.next());
        let got = reg_update(reg, m, v);
        assert_eq!(got & !m, reg & !m, "bits outside {m:#x} changed");
        assert_eq!(got & m, (v << l) & m);
    }
}

#[test]
fn popcount_ffs_fls_match_std() {
    let mut r = Rnd(12345);
    for i in 0..100_000 {
        let x = r.sample(i);
        assert_eq!(popcount32(x), x.count_ones(), "popcount32({x:#x})");
        assert_eq!(ffs32(x), if x == 0 { 0 } else { x.trailing_zeros() + 1 }, "ffs32({x:#x})");
        assert_eq!(fls32(x), 32 - x.leading_zeros(), "fls32({x:#x})");
    }
    assert_eq!(ffs32(0), 0);
    assert_eq!(fls32(0), 0);
    assert_eq!(fls32(0x8000_0000), 32);
}

#[test]
fn powers_of_two() {
    for x in 1..=70000u32 {
        assert_eq!(roundup_pow2(x), x.next_power_of_two(), "roundup_pow2({x})");
        assert_eq!(is_pow2(x), x.is_power_of_two(), "is_pow2({x})");
    }
    assert!(!is_pow2(0));
    assert!(is_pow2(0x8000_0000));
    assert!(!is_pow2(0xffff_ffff));
    assert_eq!(roundup_pow2(0x8000_0000), 0x8000_0000);
    assert_eq!(roundup_pow2(0x4000_0001), 0x8000_0000);
    assert_eq!(roundup_pow2(1), 1);
}

#[test]
fn bswap_reads_fdt_header() {
    // A device tree blob starts with the big-endian magic 0xd00dfeed.
    let raw = u32::from_le_bytes([0xd0, 0x0d, 0xfe, 0xed]); // what a little-endian load sees
    assert_eq!(bswap32(raw), 0xd00d_feed);
    assert_eq!(bswap32(0x1122_3344), 0x4433_2211);
    assert_eq!(bswap32(0x0000_00ff), 0xff00_0000);

    let mut r = Rnd(99);
    for i in 0..20000 {
        let x = r.sample(i);
        assert_eq!(bswap32(x), x.swap_bytes(), "bswap32({x:#x})");
        assert_eq!(bswap32(bswap32(x)), x);
    }
}

#[test]
fn gpio_uart_pins() {
    let mut gpfsel = [0u32; 6];

    // UART0 on a Pi 4: GPIO14 = TXD0, GPIO15 = RXD0, both ALT0.
    gpio_set_function(&mut gpfsel, 14, GpioFunc::Alt0);
    gpio_set_function(&mut gpfsel, 15, GpioFunc::Alt0);
    assert_eq!(gpfsel[1], 0x0002_4000);
    assert_eq!(gpfsel[0] | gpfsel[2] | gpfsel[3] | gpfsel[4] | gpfsel[5], 0);
    assert_eq!(gpio_get_function(&gpfsel, 14), GpioFunc::Alt0);

    // Pin 14 was an output, neighbours are busy: only its three bits change.
    gpfsel[1] = (0x3fff_ffff & !(7 << 12)) | (1 << 12);
    gpio_set_function(&mut gpfsel, 14, GpioFunc::Alt5);
    assert_eq!(gpfsel[1], (0x3fff_ffff & !(7 << 12)) | (2 << 12));

    // Pins 9, 10, 19 and 57 sit at the edges of their registers.
    gpfsel = [0; 6];
    gpio_set_function(&mut gpfsel, 9, GpioFunc::Alt3);
    gpio_set_function(&mut gpfsel, 10, GpioFunc::Out);
    gpio_set_function(&mut gpfsel, 19, GpioFunc::Alt4);
    gpio_set_function(&mut gpfsel, 57, GpioFunc::Alt2);
    assert_eq!(gpfsel[0], 7 << 27);
    assert_eq!(gpfsel[1], (3 << 27) | 1);
    assert_eq!(gpfsel[5], 6 << 21);
    assert_eq!(gpio_get_function(&gpfsel, 19), GpioFunc::Alt4);
    assert_eq!(gpio_get_function(&gpfsel, 57), GpioFunc::Alt2);
    assert_eq!(gpio_get_function(&gpfsel, 58), GpioFunc::In);
}
