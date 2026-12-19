import functools
import random
import unittest
from pathlib import Path

from search import partition_point, sym_cmp, sym_lookup
from symtab import Sym, symtab_load

SAMPLES = Path(__file__).resolve().parents[2] / "samples"
BY_CMP = functools.cmp_to_key(sym_cmp)


def sym(addr, name):
    return Sym(addr, "T", name)


def search_below(n, k):
    """True for i < k. A correct search needs at most 65 calls; after 200 it has gone
    wrong, so answer False from then on: the loop ends instead of hanging the test."""
    calls = [0]

    def pred(i):
        calls[0] += 1
        return calls[0] <= 200 and i < k
    return partition_point(n, pred), calls[0]


class TestPartitionPoint(unittest.TestCase):
    def test_small(self):
        for n in range(20):
            for k in range(n + 1):
                self.assertEqual(search_below(n, k)[0], k, f"n {n} k {k}")

    def test_huge_n(self):
        # A "virtual array" of almost 2**64 elements: only the predicate exists.
        n = 2**64 - 4
        for k in (0, 1, 2**63, 2**63 + 7, n - 1, n):
            got, calls = search_below(n, k)
            self.assertEqual(got, k)
            self.assertLessEqual(calls, 65)  # log2(2**64) + 1


class TestLookup(unittest.TestCase):
    def test_sym_cmp_orders_64bit_addresses(self):
        a, b = sym(0x1000, "low"), sym(0xFFFF_8000_0800_0000, "high")
        c, d = sym(0x1_0000_1000, "above_4g"), sym(0xFFFF_8000_0800_0000, "alias")
        self.assertEqual(sym_cmp(a, b), -1)
        self.assertEqual(sym_cmp(b, a), 1)
        self.assertEqual(sym_cmp(a, c), -1)
        self.assertEqual(sym_cmp(d, b), -1)  # same address: "alias" < "high"
        self.assertEqual(sym_cmp(b, b), 0)

    def test_lookup_edges(self):
        s = [sym(0x1000, "first"), sym(0x1040, "__memcpy"), sym(0x1040, "memcpy"), sym(0x1100, "last")]
        self.assertIsNone(sym_lookup(s, 0x0FFF))
        r = sym_lookup(s, 0x1000)
        self.assertTrue(r.sym is s[0] and r.offset == 0 and r.size == 0x40)
        r = sym_lookup(s, 0x103F)
        self.assertTrue(r.sym is s[0] and r.offset == 0x3F)
        r = sym_lookup(s, 0x1044)
        self.assertIs(r.sym, s[1], "the first name at that address")  # not the alias
        self.assertEqual((r.offset, r.size), (4, 0xC0))
        r = sym_lookup(s, 0x1180)
        self.assertTrue(r.sym is s[3] and r.offset == 0x80 and r.size == 0)  # last: size unknown
        self.assertIsNone(sym_lookup([], 0x1000))

    def test_sample_system_map(self):
        t = symtab_load((SAMPLES / "System.map").read_text())
        self.assertEqual(len(t), 53)  # the two data symbols are skipped
        t.sort(key=BY_CMP)
        self.assertTrue(all(x.addr <= y.addr for x, y in zip(t, t[1:])))
        r = sym_lookup(t, 0xFFFF_8000_0800_231C)  # pc from samples/oops.txt
        self.assertEqual((r.sym.name, r.offset, r.size), ("mydrv_read_reg", 0x1C, 0x2C0))
        self.assertEqual(sym_lookup(t, 0xFFFF_8000_0800_0B40).sym.name, "__memcpy")

    def test_matches_linear_scan(self):
        base, rng = 0xFFFF_8000_0800_0000, random.Random(37)
        s = sorted((sym(base + rng.randrange(200_000) * 4, f"f{rng.randrange(1000)}") for _ in range(5000)), key=BY_CMP)
        for _ in range(1000):
            a = base + rng.randrange(820_000) - 1000
            below = [x for x in s if x.addr <= a]  # largest address <= a; first among equals
            r = sym_lookup(s, a)
            if not below:
                self.assertIsNone(r, hex(a))
                continue
            w = next(x for x in below if x.addr == below[-1].addr)
            size = next((x.addr - w.addr for x in s if x.addr > w.addr), 0)
            self.assertTrue(r.sym is w and r.offset == a - w.addr and r.size == size, hex(a))


if __name__ == "__main__":
    unittest.main()
