import random
import unittest
from pathlib import Path

from graph import Graph
from toposort import find_cycle, toposort

SAMPLES = Path(__file__).resolve().parents[2] / "samples"


def build(spec):
    """"a>b b>c x ...": edges, or a lone node."""
    g = Graph()
    for tok in spec.split():
        if ">" in tok:
            a, b = tok.split(">")
            g.edge(g.node(a), g.node(b))
        else:
            g.node(tok)
    g.finish()
    return g


def valid_order(g, order):
    """Every node exactly once, and every edge pointing forward."""
    if sorted(order) != list(range(len(g))):
        return False
    pos = {v: i for i, v in enumerate(order)}
    return all(pos[a] < pos[b] for a, b in g.edges)


def valid_cycle(g, c):
    """Distinct nodes, each with an edge to the next and the last back to the first."""
    return bool(c) and len(set(c)) == len(c) and all(c[(i + 1) % len(c)] in g.out(v) for i, v in enumerate(c))


class TestToposort(unittest.TestCase):
    def test_chain_and_diamond(self):
        g = build("fetch>unpack unpack>patch patch>configure configure>compile")
        self.assertTrue(valid_order(g, toposort(g)))
        g = build("d c b a a>b a>c b>d c>d")  # indexes 0..3, edges form a diamond
        self.assertTrue(valid_order(g, toposort(g)))
        self.assertEqual(find_cycle(g), [])

    def test_ties_come_out_in_index_order(self):
        # No edges at all, then a fan-out: the FIFO order is fully determined.
        g = build("n0 n1 n2 n3 n4 n0>n4 n0>n3")
        self.assertEqual(toposort(g), [0, 1, 2, 4, 3])

    def test_cycle_is_reported(self):
        g = build("a>b b>c c>d d>b x>a d>y")
        self.assertLess(len(toposort(g)), len(g))
        c = find_cycle(g)
        self.assertEqual(len(c), 3)  # b -> c -> d -> b; a, x, y are not on it
        self.assertTrue(valid_cycle(g, c))

    def test_self_loop(self):
        g = build("a>b b>b")
        self.assertLess(len(toposort(g)), len(g))
        self.assertEqual(find_cycle(g), [1])

    def test_long_chain_needs_no_recursion(self):
        g = build(" ".join(f"t{i}>t{i + 1}" for i in range(5000)) + " t5000>t2500")
        self.assertEqual(len(find_cycle(g)), 2501)

    def test_sample_image_tasks(self):
        g = Graph()
        g.load((SAMPLES / "image.tasks").read_text())
        self.assertEqual(len(g), 35)
        order = toposort(g)
        self.assertTrue(valid_order(g, order))
        at = {g.names[v]: i for i, v in enumerate(order)}
        self.assertEqual(at["zlib.do_fetch"], 0)
        self.assertLess(at["zlib.do_install"], at["openssl.do_configure"])
        self.assertEqual(at["core-image-mylab.do_rootfs"], 32)  # only the image tasks come after

    def test_sample_loop_is_found(self):
        g = Graph()
        g.load((SAMPLES / "loop.tasks").read_text())
        self.assertLess(len(toposort(g)), len(g))
        self.assertTrue(valid_cycle(g, find_cycle(g)))

    def test_random_graphs(self):
        # Random DAGs (edges from lower to higher hidden rank), then one edge reversed.
        rng = random.Random(17)
        for _ in range(10):
            n = 200 + rng.randrange(1500)
            g = Graph()
            for i in range(n):
                g.node(f"t{i}")
            rank = list(range(n))
            rng.shuffle(rank)  # hide the order
            for _ in range(n * 4):
                a, b = rng.randrange(n), rng.randrange(n)
                if rank[a] != rank[b]:
                    g.edge(a, b) if rank[a] < rank[b] else g.edge(b, a)
            g.finish()
            self.assertTrue(valid_order(g, toposort(g)))
            self.assertEqual(find_cycle(g), [])
            a, b = rng.choice(g.edges)  # close a cycle: an existing edge, backwards
            g.edge(b, a)
            g.finish()
            self.assertLess(len(toposort(g)), n)
            self.assertTrue(valid_cycle(g, find_cycle(g)))


if __name__ == "__main__":
    unittest.main()
