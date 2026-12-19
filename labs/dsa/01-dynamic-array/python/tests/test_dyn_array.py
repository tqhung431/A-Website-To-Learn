import gc
import unittest
import weakref

from dyn_array import MAX_CAPACITY, DynArray


def contents(v):
    return [v[i] for i in range(len(v))]


class Token:
    pass


class TestDynArray(unittest.TestCase):
    def test_append_pop_lifo(self):
        v = DynArray()
        for i in range(10):
            v.append(i * i)
        self.assertEqual(len(v), 10)
        for i in reversed(range(10)):
            self.assertEqual(v.pop(), i * i)
        with self.assertRaises(IndexError):
            v.pop()

    def test_growth_is_geometric(self):
        v = DynArray()
        v.append(1)
        self.assertEqual(v.capacity, 4)
        for i in range(100_000):
            v.append(i)
        self.assertEqual(len(v), 100_001)
        # 4, 8, 16, ... 131072: 16 allocations. Growing by +1 would need 100001.
        self.assertLessEqual(v.reallocs, 20)
        self.assertTrue(len(v) <= v.capacity < 2 * len(v) + 4)

    def test_getitem_bounds(self):
        v = DynArray()
        with self.assertRaises(IndexError):
            v[0]
        v.append(7)
        self.assertEqual(v[0], 7)
        with self.assertRaises(IndexError):
            v[1]

    def test_insert_and_remove_shift(self):
        v = DynArray()
        v.insert(0, 3)  # [3]
        v.insert(0, 1)  # [1 3]
        v.insert(1, 2)  # [1 2 3]
        v.insert(3, 4)  # [1 2 3 4]: i == len appends
        with self.assertRaises(IndexError):
            v.insert(9, 0)
        self.assertEqual(contents(v), [1, 2, 3, 4])
        self.assertEqual(v.remove(0), 1)
        self.assertEqual(v.remove(2), 4)
        with self.assertRaises(IndexError):
            v.remove(2)
        self.assertEqual(contents(v), [2, 3])

    def test_many_inserts_at_front(self):
        v = DynArray()
        for i in range(1000):
            v.insert(0, i)
        self.assertEqual(contents(v), list(reversed(range(1000))))

    def test_reserve_rejects_overflow(self):
        v = DynArray()
        v.append(42)
        with self.assertRaises(OverflowError):
            v.reserve(MAX_CAPACITY + 1)  # refused before anything is allocated
        self.assertEqual(contents(v), [42])
        self.assertEqual((v.capacity, v.reallocs), (4, 1))
        v.reserve(2)  # smaller than the capacity: nothing to do
        self.assertEqual((v.capacity, v.reallocs), (4, 1))
        v.reserve(100)
        self.assertEqual((v.capacity, v.reallocs, contents(v)), (100, 2, [42]))

    def test_removed_elements_are_released(self):
        # A slot past len that still points at an old element keeps it alive: a leak.
        v = DynArray()
        tokens = [Token() for _ in range(50)]
        refs = [weakref.ref(t) for t in tokens]
        for t in tokens:
            v.append(t)
        self.assertIs(v[10], tokens[10])  # stored, not copied
        v.remove(3)
        v.pop()
        del tokens, t
        gc.collect()
        self.assertIsNone(refs[3](), "remove() left a reference behind")
        self.assertIsNone(refs[49](), "pop() left a reference behind")
        self.assertEqual(sum(r() is not None for r in refs), 48)

    def test_does_not_lean_on_list_methods(self):
        # The storage must be fixed-size: its length only changes in _grow_to().
        v = DynArray()
        sizes = set()
        for i in range(300):
            v.insert(i // 2, i)
            sizes.add(len(v._slots))
            if i % 3 == 0:
                v.remove(0)
        self.assertLessEqual(sizes, {4, 8, 16, 32, 64, 128, 256}, "storage changed size outside _grow_to")
        self.assertEqual(len(v._slots), v.capacity)


if __name__ == "__main__":
    unittest.main()
