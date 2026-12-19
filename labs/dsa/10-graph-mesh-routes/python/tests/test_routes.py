import random
import unittest
from pathlib import Path

from mesh import Mesh
from routes import Dsu, mesh_bfs, mesh_components, mesh_path

SAMPLES = Path(__file__).resolve().parents[2] / "samples"


def valid_path(m, p, src, dst):
    """The path goes src -> dst over real links."""
    return p[0] == src and p[-1] == dst and all(b in m.neighbours(a) for a, b in zip(p, p[1:]))


def random_mesh(rng, n, links):
    m = Mesh(n)
    for _ in range(links):
        m.link(rng.randrange(n), rng.randrange(n))
    return m


class TestBfs(unittest.TestCase):
    def test_chain_distances(self):
        m = Mesh(10)
        for i in range(9):
            m.link(i, i + 1)
        r = mesh_bfs(m, 0)
        self.assertEqual(r.reached, 10)
        self.assertEqual(r.dist, list(range(10)))
        self.assertEqual((r.parent[0], r.parent[9]), (None, 8))
        p = mesh_path(r.parent, 0, 9)
        self.assertEqual(len(p), 10)
        self.assertTrue(valid_path(m, p, 0, 9))
        self.assertEqual(mesh_path(r.parent, 0, 0), [0])  # a route to yourself is one node

    def test_grid_is_manhattan_distance(self):
        w = 40
        m = Mesh(w * w)
        for y in range(w):
            for x in range(w):
                if x + 1 < w:
                    m.link(y * w + x, y * w + x + 1)
                if y + 1 < w:
                    m.link(y * w + x, (y + 1) * w + x)
        r = mesh_bfs(m, 0)
        self.assertEqual(r.reached, w * w)
        for v in range(w * w):
            self.assertEqual(r.dist[v], v % w + v // w)
            p = mesh_path(r.parent, 0, v)
            self.assertTrue(len(p) == v % w + v // w + 1 and valid_path(m, p, 0, v))

    def test_unreachable_nodes(self):
        m = Mesh(6)
        m.link(0, 1)
        m.link(1, 2)
        m.link(3, 4)  # 3-4 is an island, 5 is alone
        r = mesh_bfs(m, 1)
        self.assertEqual(r.reached, 3)
        self.assertEqual(r.dist[3:], [None, None, None])
        self.assertIsNone(r.parent[4])
        self.assertIsNone(mesh_path(r.parent, 1, 4))
        self.assertEqual(mesh_components(m)[0], 3)

    def test_random_meshes_match_relaxation(self):
        # BFS distances against repeated relaxation (Bellman-Ford with weight 1).
        rng = random.Random(23)
        for _ in range(5):
            n = 300 + rng.randrange(700)
            m = random_mesh(rng, n, n * (1 + rng.randrange(3)))
            src = rng.randrange(n)
            ref = [None] * n
            ref[src] = 0
            changed = True
            while changed:
                changed = False
                for v in range(n):
                    for w in m.neighbours(v):
                        if ref[w] is not None and (ref[v] is None or ref[w] + 1 < ref[v]):
                            ref[v] = ref[w] + 1
                            changed = True
            r = mesh_bfs(m, src)
            self.assertEqual(r.reached, sum(d is not None for d in ref))
            self.assertEqual(r.dist, ref)
            for v in range(n):
                if ref[v] is not None:
                    p = mesh_path(r.parent, src, v)
                    self.assertTrue(len(p) == ref[v] + 1 and valid_path(m, p, src, v))


class TestDsu(unittest.TestCase):
    def test_union_find(self):
        d = Dsu(8)
        self.assertTrue(d.unite(0, 1))
        self.assertTrue(d.unite(2, 3))
        self.assertFalse(d.unite(1, 0))  # already together
        self.assertTrue(d.unite(3, 1))
        self.assertEqual(d.find(0), d.find(2))
        self.assertNotEqual(d.find(4), d.find(0))
        self.assertEqual((d.set_size(3), d.set_size(7)), (4, 1))

    def test_stays_shallow(self):
        # unite(i + 1, i) in order (the new node first): union by size keeps every node
        # within log2(n) of its root.
        n = 4096
        d = Dsu(n)
        for i in range(n - 1):
            d.unite(i + 1, i)

        def depth(x):
            k = 0
            while d.parent_of(x) != x and k < n:
                x, k = d.parent_of(x), k + 1  # walk without compressing
            return k
        self.assertLessEqual(max(depth(x) for x in range(n)), 12)  # log2(4096)
        self.assertEqual(d.set_size(0), n)

    def test_components_match_label_propagation(self):
        rng = random.Random(29)
        for _ in range(5):
            n = 500 + rng.randrange(1000)
            m = random_mesh(rng, n, n * 2 // 3)
            label = list(range(n))  # model: label propagation until stable
            changed = True
            while changed:
                changed = False
                for v in range(n):
                    for w in m.neighbours(v):
                        if label[w] < label[v]:
                            label[v], changed = label[w], True
            count, d = mesh_components(m)
            self.assertEqual(count, sum(label[v] == v for v in range(n)))
            for v in range(n):
                self.assertEqual(d.find(v), d.find(label[v]))

    def test_sample_mesh_router_failure(self):
        m = Mesh.load((SAMPLES / "home.mesh").read_text())
        self.assertEqual(len(m), 15)
        coord, stairs, attic, garage = (m.find(x) for x in
                                        ("coordinator", "router-stairs", "router-attic", "temp-garage"))
        r = mesh_bfs(m, coord)
        self.assertEqual((r.reached, r.dist[garage]), (15, 5))
        self.assertEqual(mesh_components(m)[0], 1)
        m.isolate(stairs)  # the stairs router loses power
        r = mesh_bfs(m, coord)
        self.assertEqual(r.reached, 7)
        self.assertEqual((r.dist[attic], r.dist[garage]), (None, None))
        self.assertEqual(mesh_components(m)[0], 4)  # main part, attic+garage, bedroom, the dead router


if __name__ == "__main__":
    unittest.main()
