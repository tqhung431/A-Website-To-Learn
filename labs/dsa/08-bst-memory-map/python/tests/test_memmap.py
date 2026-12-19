import random
import unittest

from memmap import U64_MAX, MemoryMap, OverlapError, Region


def sorted_and_disjoint(m):
    """In-order walk: the count if bases strictly increase and regions do not overlap."""
    n, prev, p = 0, None, m.first()
    while p is not None:
        if prev is not None and p.base <= prev.last:
            return None
        n += 1
        if n > 100_000:
            return None
        prev, p = p, m.next(p)
    return n


def unlinked(r):
    return (r.parent, r.left, r.right) == (None, None, None)


class TestMemoryMap(unittest.TestCase):
    def test_insert_and_find(self):
        m = MemoryMap()
        a, b, c = Region(0x1000, 0x100, "a"), Region(0x3000, 0x1000, "b"), Region(0x2000, 0x10, "c")
        for r in (a, b, c):
            m.insert(r)
        self.assertIs(m.find(0x1000), a)  # first byte
        self.assertIs(m.find(0x10FF), a)  # last byte
        self.assertIsNone(m.find(0x1100))  # one past the end
        self.assertIs(m.find(0x200F), c)
        self.assertIs(m.find(0x3800), b)
        self.assertIsNone(m.find(0))
        self.assertIsNone(m.find(U64_MAX))
        self.assertEqual(m.check_links(), 3)

    def test_rejects_overlaps_and_bad_sizes(self):
        m = MemoryMap()
        a = Region(0x1000, 0x1000, "a")  # [0x1000, 0x1fff]
        m.insert(a)
        for base, size in ((0x1000, 0x1000), (0x0800, 0x0900), (0x1FFF, 0x10),
                           (0x0F00, 0x101), (0x1400, 0x10), (0x0, 0x10000)):
            with self.assertRaises(OverlapError, msg=f"{base:#x}+{size:#x}") as cm:
                m.insert(Region(base, size))
            self.assertIs(cm.exception.other, a)
        m.insert(Region(0x0, 0x1000, "before"))  # touching: fine
        m.insert(Region(0x2000, 0x1000, "after"))
        for bad in (Region(0x9000, 0, "empty"), Region(U64_MAX - 0xFFF, 0x2000, "wraps")):
            with self.assertRaises(ValueError):
                m.insert(bad)
        top = Region(U64_MAX - 0xFFF, 0x1000, "top")  # ends exactly at 2**64
        m.insert(top)
        self.assertIs(m.find(U64_MAX), top)
        self.assertEqual(m.check_links(), 4)

    def test_in_order_iteration(self):
        m = MemoryMap()
        rs = [Region(i * 0x100, 0x80) for i in range(100)]
        random.Random(3).shuffle(rs)  # inserted in shuffled order
        for r in rs:
            m.insert(r)
        self.assertEqual(m.first().base, 0)
        self.assertEqual(sorted_and_disjoint(m), 100)

    def test_erase_all_cases(self):
        #              50
        #          30       70
        #        20  40   60   80
        #                   65
        m = MemoryMap()
        r = [Region(b * 0x100, 0x10, str(b)) for b in (50, 30, 70, 20, 40, 60, 80, 65)]
        for x in r:
            m.insert(x)
        self.assertEqual(m.check_links(), 8)
        m.erase(r[3])  # 20: leaf
        self.assertTrue(unlinked(r[3]))
        self.assertEqual(m.check_links(), 7)
        m.erase(r[5])  # 60: only a right child (65)
        self.assertEqual(m.check_links(), 6)
        self.assertIs(r[2].left, r[7])
        m.erase(r[2])  # 70: two children, successor 80 is its direct child
        self.assertEqual(m.check_links(), 5)
        m.erase(r[0])  # 50: the root, two children, successor 65 is deeper
        self.assertEqual(m.check_links(), 4)
        self.assertIs(m.root, r[7])  # 65 moved up: the node, not a copy of its key
        self.assertEqual(r[7].base, 65 * 0x100)
        self.assertEqual(sorted_and_disjoint(m), 4)
        self.assertIsNone(m.find(50 * 0x100))
        self.assertIs(m.find(80 * 0x100), r[6])
        for x in r:
            if m.is_linked(x):
                m.erase(x)
        self.assertIsNone(m.root)

    def test_matches_reference_model(self):
        # Random insert / erase / find in a small address space, against a plain list.
        n, space, rng = 128, 1 << 16, random.Random(5)
        m = MemoryMap()
        rs = [Region(0, 1) for _ in range(n)]
        inside = [False] * n
        for op in range(20_000):
            i, k = rng.randrange(n), rng.randrange(3)
            if k == 0 and not inside[i]:
                r = rs[i]
                r.base, r.size = rng.randrange(space), 1 + rng.randrange(512)
                clash = any(inside[j] and r.base <= rs[j].last and rs[j].base <= r.last for j in range(n))
                try:
                    m.insert(r)
                    ok = True
                except OverlapError:
                    ok = False
                self.assertEqual(ok, not clash, op)
                inside[i] = ok
            elif k == 1 and inside[i]:
                m.erase(rs[i])
                inside[i] = False
            else:
                addr = rng.randrange(space)
                want = next((rs[j] for j in range(n) if inside[j] and rs[j].base <= addr <= rs[j].last), None)
                self.assertIs(m.find(addr), want, op)
            if k == 1 or op % 64 == 0:
                cnt = sum(inside)
                self.assertEqual(m.check_links(), cnt, f"links broken after op {op}")
                self.assertEqual(sorted_and_disjoint(m), cnt, f"order broken after op {op}")

    def test_sorted_input_degenerates(self):
        # A plain BST has no balancing: sorted input makes it a linked list.
        rng = random.Random(9)
        asc = MemoryMap()
        for i in range(512):
            asc.insert(Region(i << 12, 0x1000))
        rnd = MemoryMap()
        rs = [Region((rng.getrandbits(31) << 12) | (i << 44), 0x1000) for i in range(512)]
        rng.shuffle(rs)
        for r in rs:
            rnd.insert(r)
        self.assertEqual(asc.height(), 512)
        self.assertTrue(10 <= rnd.height() < 40, rnd.height())  # about 2-3x log2(512)


if __name__ == "__main__":
    unittest.main()
