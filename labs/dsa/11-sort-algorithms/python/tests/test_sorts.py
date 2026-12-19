import ast
import random
import unittest
from pathlib import Path

import sorts

from sorts import hsort, isort, msort


class NoSort(list):
    """A list whose built-in sort is off limits: it is the thing you are writing."""

    def sort(self, *args, **kwargs):
        raise AssertionError("list.sort() called: write the sort yourself")


def run(algo, a, less):
    g = NoSort(a)
    if algo is msort:
        msort(g, NoSort([None] * len(a)), less)
    else:
        algo(g, less)
    a[:] = g


def lt(x, y):
    return x < y


class Counter:
    def __init__(self):
        self.n = 0

    def __call__(self, x, y):
        self.n += 1
        return x < y


class Base:
    algo = None
    maxn = 4097

    def setUp(self):
        self.rng = random.Random(31)

    def test_patterns(self):
        for n in (0, 1, 2, 3, 7, 64, 1000, 4097):
            if n > self.maxn:
                continue
            for pat in range(5):
                a = [(self.rng.getrandbits(32), i, n - i, 42, i if i < n // 2 else n - i)[pat] for i in range(n)]
                want = sorted(a)
                run(self.algo, a, lt)
                self.assertEqual(a, want, f"n = {n}, pattern {pat}")

    def test_strings_and_objects(self):
        s = [f"a string #{self.rng.randrange(1000)}" for _ in range(300)]
        want = sorted(s)
        run(self.algo, s, lt)
        self.assertEqual(s, want)
        objs = [[self.rng.randrange(1000)] for _ in range(300)]  # sort by a key
        ids = {id(o) for o in objs}
        run(self.algo, objs, lambda x, y: x[0] < y[0])
        self.assertTrue(all(objs[i][0] <= objs[i + 1][0] for i in range(299)))
        self.assertEqual({id(o) for o in objs}, ids)  # the same objects, moved, not copied


class StableBase(Base):
    def test_stable(self):
        recs = [(self.rng.randrange(10), i) for i in range(2000)]  # (key, original position)
        run(self.algo, recs, lambda x, y: x[0] < y[0])
        self.assertEqual(recs, sorted(recs))  # equal keys kept their original order


class TestInsertion(StableBase, unittest.TestCase):
    algo = staticmethod(isort)
    maxn = 1000

    def test_sorted_input_is_linear(self):
        c = Counter()
        isort(NoSort(range(1000)), c)
        self.assertEqual(c.n, 999)  # already sorted: one comparison per element


class TestMerge(StableBase, unittest.TestCase):
    algo = staticmethod(msort)

    def test_n_log_n(self):
        n = 1 << 14
        a = [self.rng.getrandbits(32) for _ in range(n)]
        c = Counter()
        a = NoSort(a)
        msort(a, [None] * n, c)
        self.assertEqual(a, sorted(a))
        self.assertTrue(0 < c.n <= n * 14, c.n)  # n log2 n


class TestHeap(Base, unittest.TestCase):
    algo = staticmethod(hsort)

    def test_n_log_n_even_on_sorted_input(self):
        n = 1 << 14
        for a in ([self.rng.getrandbits(32) for _ in range(n)], list(range(n))):
            c = Counter()
            a = NoSort(a)
            hsort(a, c)
            self.assertEqual(a, sorted(a))
            # 2 n log2 n: two compares per level, and no worst case, unlike quicksort
            self.assertTrue(0 < c.n <= 2 * n * 14, c.n)


class TestNoLibrarySort(unittest.TestCase):
    def test_no_library_sort(self):
        """sorted(), list.sort(), heapq and bisect are what you write here: sorts.py may not use them."""
        tree = ast.parse(Path(sorts.__file__).read_text())
        for node in ast.walk(tree):
            used = None
            if isinstance(node, ast.Name) and node.id == "sorted":
                used = "sorted()"
            elif isinstance(node, ast.Attribute) and node.attr == "sort":
                used = ".sort()"
            elif isinstance(node, (ast.Import, ast.ImportFrom)):
                names = [a.name for a in node.names] + [getattr(node, "module", None) or ""]
                used = next((m for m in names if m.split(".")[0] in ("heapq", "bisect")), None)
            self.assertIsNone(used, f"sorts.py line {getattr(node, 'lineno', '?')}: {used} is the library's sort")
