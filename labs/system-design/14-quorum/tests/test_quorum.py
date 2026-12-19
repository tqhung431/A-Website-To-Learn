import random
import unittest

from quorum import NO_VERSION, Cluster, Node, QuorumClient, Unavailable


class NodeTest(unittest.TestCase):
    def test_keeps_the_newer_version(self):
        n = Node("a")
        n.put("k", (2, "x"), "two")
        n.put("k", (1, "z"), "one")
        self.assertEqual(n.get("k"), ((2, "x"), "two"))
        self.assertEqual(n.get("missing"), (NO_VERSION, None))


class QuorumTest(unittest.TestCase):
    def test_write_then_read_all(self):
        c = Cluster(n=3)
        q = QuorumClient(c, r=3, w=3)
        self.assertEqual(q.write("k", "v1"), (1, "c1"))
        self.assertEqual(q.write("k", "v2"), (2, "c1"))
        self.assertEqual(q.read("k"), ((2, "c1"), "v2"))

    def test_write_reaches_w_now_and_the_rest_later(self):
        c = Cluster(n=5, lag=1.0)
        QuorumClient(c, r=1, w=2).write("k", "v")
        self.assertEqual(sum(n.get("k")[1] == "v" for n in c.nodes), 2)
        c.tick(0.5)
        self.assertEqual(sum(n.get("k")[1] == "v" for n in c.nodes), 2)
        c.tick(1.0)
        self.assertEqual(sum(n.get("k")[1] == "v" for n in c.nodes), 5)

    def test_read_returns_the_newest_reply(self):
        c = Cluster(n=3)
        c.nodes[0].put("k", (5, "a"), "new")
        c.nodes[1].put("k", (3, "a"), "old")
        self.assertEqual(QuorumClient(c, r=3, w=1).read("k", repair=False), ((5, "a"), "new"))

    def test_read_repair_fixes_the_replying_nodes(self):
        c = Cluster(n=3)
        c.nodes[0].put("k", (5, "a"), "new")
        q = QuorumClient(c, r=3, w=1)
        q.read("k")
        self.assertEqual(q.repairs, 2)
        self.assertTrue(all(n.get("k") == ((5, "a"), "new") for n in c.nodes))
        q.read("k")
        self.assertEqual(q.repairs, 2, "nothing left to repair")

    def test_no_repair_when_asked_not_to(self):
        c = Cluster(n=3)
        c.nodes[0].put("k", (5, "a"), "new")
        QuorumClient(c, r=3, w=1).read("k", repair=False)
        self.assertEqual(c.nodes[1].get("k"), (NO_VERSION, None))

    def test_writer_learns_the_counter_from_a_read_quorum(self):
        c = Cluster(n=3)
        QuorumClient(c, r=2, w=2, writer="a").write("k", 1)
        self.assertEqual(QuorumClient(c, r=2, w=2, writer="b").write("k", 2), (2, "b"))

    def test_concurrent_writers_agree_on_a_winner(self):
        c = Cluster(n=3)
        c.nodes[0].put("k", (1, "a"), "from a")  # both read counter 0 and wrote counter 1
        c.nodes[1].put("k", (1, "b"), "from b")
        self.assertEqual(QuorumClient(c, r=3, w=3).read("k"), ((1, "b"), "from b"))
        self.assertTrue(all(n.get("k")[1] == "from b" for n in c.nodes))

    def test_unavailable_without_a_quorum(self):
        c = Cluster(n=3)
        c.nodes[0].up = c.nodes[1].up = False
        q = QuorumClient(c, r=2, w=1)
        with self.assertRaises(Unavailable):
            q.read("k")
        with self.assertRaises(Unavailable):
            q.write("k", "v")
        QuorumClient(c, r=1, w=1).write("k", "v")

    def test_down_nodes_miss_late_deliveries(self):
        c = Cluster(n=3, lag=1.0)
        QuorumClient(c, r=1, w=1).write("k", "v")
        for n in c.nodes:
            if n.get("k")[1] is None:
                n.up = False
        c.tick(2.0)
        self.assertEqual(sum(n.get("k")[1] == "v" for n in c.nodes), 1)


class OverlapTest(unittest.TestCase):
    def stale(self, r, w, seed):
        c = Cluster(n=3, lag=0.5, seed=seed)
        writer, reader = QuorumClient(c, r, w, "w"), QuorumClient(c, r, w, "r")
        rng = random.Random(seed)
        bad, t = 0, 0.0
        for i in range(300):
            t += 2
            c.tick(t)
            v = writer.write("k", i)
            c.tick(t + rng.uniform(0, 0.4))
            bad += reader.read("k")[0] < v
        return bad

    def test_overlapping_quorums_are_never_stale(self):
        for seed in range(5):
            for r, w in [(2, 2), (1, 3), (3, 1)]:
                self.assertEqual(self.stale(r, w, seed), 0, (r, w, seed))

    def test_without_overlap_reads_can_be_stale(self):
        self.assertGreater(self.stale(1, 1, 0), 50)
        self.assertGreater(self.stale(1, 2, 0), 20)


if __name__ == "__main__":
    unittest.main()
