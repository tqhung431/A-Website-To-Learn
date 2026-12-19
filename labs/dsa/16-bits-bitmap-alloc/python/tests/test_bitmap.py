import random
import unittest

from bitmap import (BitmapPool, bitmap_clear, bitmap_set, find_next_bit, find_next_zero_area,
                    find_next_zero_bit)
from words import BITS_PER_WORD, WORD_MASK, test_bit, words_for

SIZES = [1, 63, 64, 65, 127, 128, 130, 200, 1000]


def as_int(bmap, size):
    """The first size bits of a map as one Python int: a whole-map compare in one step."""
    v = 0
    for i, w in enumerate(bmap):
        v |= w << (i * BITS_PER_WORD)
    return v & ((1 << size) - 1)


def map_random(rng, size, density):
    """A map and its model (an int) with density/16 of the bits set; the padding past
    size is random too."""
    model = 0
    for i in range(size):
        if rng.randrange(16) < density:
            model |= 1 << i
    bmap = []
    for k in range(words_for(size)):
        pad = rng.getrandbits(64) & ~((1 << max(0, min(64, size - 64 * k))) - 1)
        bmap.append(((model >> (64 * k)) & WORD_MASK) | pad)
    return bmap, model


def area_model(model, size, start, nr, mask):
    c = (start + mask) & ~mask
    want = (1 << nr) - 1
    while c < size and nr <= size - c:
        if (model >> c) & want == 0:
            return c
        c += mask + 1
    return size


class TestBitmap(unittest.TestCase):
    def test_set_and_clear_ranges(self):
        size = 300
        m, model = [0] * words_for(size), 0
        bitmap_set(m, 60, 10)  # crosses the first word boundary
        self.assertEqual(m[:2], [0xF000_0000_0000_0000, 0x3F])
        bitmap_clear(m, 62, 3)
        self.assertEqual(m[:2], [0x3000_0000_0000_0000, 0x3E])
        bitmap_set(m, 0, 0)
        bitmap_clear(m, 0, 0)
        m = [0] * words_for(size)
        rng = random.Random(1)
        for rnd in range(3000):
            start = rng.randrange(size)
            length = rng.randrange(size - start + 1)
            bits = ((1 << length) - 1) << start
            if rng.randrange(2):
                bitmap_set(m, start, length)
                model |= bits
            else:
                bitmap_clear(m, start, length)
                model &= ~bits
            self.assertTrue(all(0 <= w <= WORD_MASK for w in m), "a word is not 64 bits")
            self.assertEqual(as_int(m, size), model, f"round {rnd}: {start}+{length}")
        bitmap_set(m, 0, size)  # whole map, last word partial
        self.assertEqual(find_next_zero_bit(m, size, 0), size)
        exact = [0, 0]
        bitmap_set(exact, 0, 128)  # ends on a word boundary
        self.assertEqual(exact, [WORD_MASK, WORD_MASK])

    def test_find_next_matches_model(self):
        rng = random.Random(88172645463325252)
        for size in SIZES:
            for density in range(0, 17, 4):
                m, model = map_random(rng, size, density)
                for start in range(size + 2):
                    rest = range(min(start, size), size)
                    one = next((i for i in rest if model >> i & 1), size)
                    zero = next((i for i in rest if not model >> i & 1), size)
                    self.assertEqual(find_next_bit(m, size, start), one, (size, density, start))
                    self.assertEqual(find_next_zero_bit(m, size, start), zero, (size, density, start))

    def test_zero_area_matches_model(self):
        rng = random.Random(7)
        for _ in range(5000):
            size = rng.choice(SIZES)
            nr, mask = 1 + rng.randrange(24), rng.choice([0, 1, 3, 7, 15, 63, 127])
            start = rng.randrange(size + 1)
            m, model = map_random(rng, size, rng.randrange(12))
            self.assertEqual(find_next_zero_area(m, size, start, nr, mask), area_model(model, size, start, nr, mask),
                             f"size {size} start {start} nr {nr} align_mask {mask}")

    def test_pool_matches_model(self):
        n, rng = 1000, random.Random(31)
        p, live, model = BitmapPool(n), [], 0
        allocs = nomem = 0
        for rnd in range(10_000):
            if len(live) < 64 and (rng.randrange(3) or not live):
                nr = 1 + rng.randrange(16 if rng.randrange(4) else 128)
                order = rng.randrange(6)
                want = area_model(model, n, 0, nr, (1 << order) - 1)
                got = p.alloc(nr, order)
                if want == n:
                    nomem += 1
                    self.assertIsNone(got, f"round {rnd}: alloc({nr}, {order}) should fail")
                    continue
                self.assertEqual(got, want, f"round {rnd}: alloc({nr}, {order})")
                allocs += 1
                model |= ((1 << nr) - 1) << want
                live.append((want, nr))
            else:
                start, nr = live.pop(rng.randrange(len(live)))
                self.assertTrue(p.free(start, nr), f"round {rnd}: free of a live allocation failed")
                model &= ~(((1 << nr) - 1) << start)
                self.assertFalse(p.free(start, nr), f"round {rnd}: double free was not refused")
            self.assertEqual(as_int(p.map, n), model, f"round {rnd}: the map differs")
        self.assertGreater(allocs, 2500)
        self.assertGreater(nomem, 50)

    def test_pool_edges(self):
        p = BitmapPool(100)
        for nr, order in ((0, 0), (1, 64)):
            with self.assertRaises(ValueError):
                p.alloc(nr, order)
        self.assertIsNone(p.alloc(101, 0))
        self.assertEqual(p.alloc(1, 7), 0)  # align 128: only index 0 fits
        self.assertIsNone(p.alloc(1, 7))
        self.assertEqual(p.alloc(3, 2), 4)
        self.assertEqual(p.alloc(92, 0), 7)  # fills 7..98
        self.assertIsNone(p.alloc(4, 0))  # free: 1-3 and 99, no run of 4
        self.assertEqual(p.alloc(1, 0), 1)
        self.assertTrue(p.free(4, 3))
        self.assertFalse(p.free(4, 3))  # double free
        self.assertFalse(p.free(2, 1))  # never allocated
        self.assertFalse(p.free(98, 2))  # 99 is free: nothing must change
        self.assertTrue(test_bit(98, p.map))
        self.assertFalse(p.free(99, 2))  # runs past the pool
        self.assertFalse(p.free(0, 0))
        self.assertFalse(p.free(7, 2**64 - 1))  # an "overflowing" length
        self.assertEqual(p.alloc(5, 0), 2)  # 2..6


if __name__ == "__main__":
    unittest.main()
