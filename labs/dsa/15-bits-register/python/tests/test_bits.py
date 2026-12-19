import random
import unittest

from bits import (bswap32, ffs32, field_get, field_prep, fls32, genmask32, gpio_get_function,
                  gpio_set_function, is_pow2, popcount32, reg_update, roundup_pow2)
from gpio import U32, GpioFunc

EDGE = [0, 1, 2, 3, 0x8000_0000, 0x7FFF_FFFF, 0xFFFF_FFFF, 0x0001_0000, 0x0000_FFFF, 0x8000_0001, 0x5555_5555]


def samples(rng, n):
    """Edges plus random numbers with few or many bits set."""
    yield from EDGE
    for i in range(n):
        r = i % 3
        yield (rng.getrandbits(32) if r == 0 else
               rng.getrandbits(32) & rng.getrandbits(32) & rng.getrandbits(32) if r == 1 else
               rng.getrandbits(32) >> rng.randrange(32))


def field(rng):
    l = rng.randrange(32)
    return l + rng.randrange(32 - l), l


class TestBits(unittest.TestCase):
    def test_genmask_all_ranges(self):
        for h in range(32):
            for l in range(h + 1):
                self.assertEqual(genmask32(h, l), sum(1 << b for b in range(l, h + 1)), (h, l))
        self.assertEqual(genmask32(31, 0), 0xFFFF_FFFF)
        self.assertEqual(genmask32(6, 5), 0x60)

    def test_field_get_and_prep(self):
        # PL011 UARTLCR_H: WLEN is bits 6:5; 0x70 = FIFO on, 8 data bits.
        self.assertEqual(field_get(0x60, 0x70), 3)
        self.assertEqual(field_prep(0x60, 2), 0x40)
        self.assertEqual(field_prep(0x60, 7), 0x60)  # too wide: extra bits are dropped
        self.assertEqual(field_prep(0x8000_0000, U32), 0x8000_0000)
        self.assertEqual(field_get(0x8000_0000, U32), 1)
        self.assertEqual(field_get(U32, 0x1234_5678), 0x1234_5678)
        rng = random.Random(12345)
        for _ in range(10_000):
            h, l = field(rng)
            m, reg, v = genmask32(h, l), rng.getrandbits(32), rng.getrandbits(32)
            self.assertEqual(field_get(m, reg), (reg & m) >> l)
            self.assertEqual(field_prep(m, v), (v << l) & m)
            self.assertEqual(field_get(m, field_prep(m, v)), v & (m >> l))

    def test_reg_update_keeps_other_bits(self):
        self.assertEqual(reg_update(U32, 0x60, 0), 0xFFFF_FF9F)
        self.assertEqual(reg_update(0x10, 0x60, 3), 0x70)
        self.assertEqual(reg_update(0x70, 0x60, 1), 0x30)  # old field bits must be cleared
        self.assertEqual(reg_update(0, U32, 0xDEAD_BEEF), 0xDEAD_BEEF)
        rng = random.Random(777)
        for _ in range(10_000):
            h, l = field(rng)
            m, reg, v = genmask32(h, l), rng.getrandbits(32), rng.getrandbits(32)
            got = reg_update(reg, m, v)
            self.assertTrue(0 <= got <= U32, "not a 32-bit value")
            self.assertEqual(got & ~m, reg & ~m, f"bits outside {m:#x} changed")
            self.assertEqual(got & m, (v << l) & m)

    def test_popcount_ffs_fls(self):
        for x in samples(random.Random(12345), 30_000):
            self.assertEqual(popcount32(x), x.bit_count(), hex(x))
            self.assertEqual(ffs32(x), (x & -x).bit_length(), hex(x))
            self.assertEqual(fls32(x), x.bit_length(), hex(x))
        self.assertEqual((ffs32(0), fls32(0), fls32(0x8000_0000)), (0, 0, 32))

    def test_powers_of_two(self):
        for x in range(1, 70_001):
            self.assertEqual(roundup_pow2(x), 1 << (x - 1).bit_length(), x)
            self.assertEqual(is_pow2(x), x.bit_count() == 1, x)
        self.assertFalse(is_pow2(0))
        self.assertTrue(is_pow2(0x8000_0000))
        self.assertFalse(is_pow2(U32))
        self.assertEqual(roundup_pow2(0x8000_0000), 0x8000_0000)
        self.assertEqual(roundup_pow2(0x4000_0001), 0x8000_0000)
        self.assertEqual(roundup_pow2(1), 1)

    def test_bswap_reads_fdt_header(self):
        # A device tree blob starts with the big-endian magic 0xd00dfeed.
        raw = int.from_bytes(bytes([0xD0, 0x0D, 0xFE, 0xED]), "little")  # what a little-endian load sees
        self.assertEqual(bswap32(raw), 0xD00D_FEED)
        self.assertEqual(bswap32(0x1122_3344), 0x4433_2211)
        self.assertEqual(bswap32(0x0000_00FF), 0xFF00_0000)
        for x in samples(random.Random(99), 10_000):
            self.assertEqual(bswap32(x), int.from_bytes(x.to_bytes(4, "little"), "big"), hex(x))
            self.assertEqual(bswap32(bswap32(x)), x)

    def test_gpio_uart_pins(self):
        gpfsel = [0] * 6
        # UART0 on a Pi 4: GPIO14 = TXD0, GPIO15 = RXD0, both ALT0.
        gpio_set_function(gpfsel, 14, GpioFunc.ALT0)
        gpio_set_function(gpfsel, 15, GpioFunc.ALT0)
        self.assertEqual(gpfsel, [0, 0x0002_4000, 0, 0, 0, 0])
        self.assertIs(gpio_get_function(gpfsel, 14), GpioFunc.ALT0)
        # Pin 14 was an output, neighbours are busy: only its three bits change.
        gpfsel[1] = (0x3FFF_FFFF & ~(7 << 12)) | (1 << 12)
        gpio_set_function(gpfsel, 14, GpioFunc.ALT5)
        self.assertEqual(gpfsel[1], (0x3FFF_FFFF & ~(7 << 12)) | (2 << 12))
        # Pins 9, 10, 19 and 57 sit at the edges of their registers.
        gpfsel = [0] * 6
        for pin, f in ((9, GpioFunc.ALT3), (10, GpioFunc.OUT), (19, GpioFunc.ALT4), (57, GpioFunc.ALT2)):
            gpio_set_function(gpfsel, pin, f)
        self.assertEqual((gpfsel[0], gpfsel[1], gpfsel[5]), (7 << 27, (3 << 27) | 1, 6 << 21))
        self.assertIs(gpio_get_function(gpfsel, 19), GpioFunc.ALT4)
        self.assertIs(gpio_get_function(gpfsel, 57), GpioFunc.ALT2)
        self.assertIs(gpio_get_function(gpfsel, 58), GpioFunc.IN)


if __name__ == "__main__":
    unittest.main()
