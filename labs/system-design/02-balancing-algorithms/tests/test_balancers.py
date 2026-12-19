import random
import unittest

from balancers import HashRing, LeastOutstanding, PowerOfTwo, RoundRobin, h64
from sim import percentile, poisson_arrivals, run


class TestPickers(unittest.TestCase):
    def test_round_robin_ignores_load(self):
        rr = RoundRobin(3)
        self.assertEqual([rr.pick([9, 0, 0]) for _ in range(7)], [0, 1, 2, 0, 1, 2, 0])

    def test_least_outstanding(self):
        lo = LeastOutstanding(4)
        self.assertEqual(lo.pick([3, 1, 2, 1]), 1)  # tie: lowest index
        self.assertEqual(lo.pick([0, 0, 0, 0]), 0)
        self.assertEqual(lo.pick([5, 4, 3, 2]), 3)

    def test_power_of_two_never_picks_the_busiest(self):
        p2c = PowerOfTwo(10, random.Random(5))
        load = [3] * 10
        load[4] = 50  # busiest
        load[7] = 0  # idlest
        picks = [p2c.pick(load) for _ in range(5000)]
        self.assertEqual(picks.count(4), 0, "picked the busiest server")
        # The idlest wins whenever it is one of the two: probability 2/n = 20 %.
        self.assertAlmostEqual(picks.count(7) / len(picks), 0.2, delta=0.03)
        self.assertEqual(set(picks), set(range(10)) - {4})

    def test_power_of_two_is_repeatable_and_handles_one_server(self):
        a = PowerOfTwo(6, random.Random(9))
        b = PowerOfTwo(6, random.Random(9))
        self.assertEqual([a.pick([0] * 6) for _ in range(50)], [b.pick([0] * 6) for _ in range(50)])
        self.assertEqual(PowerOfTwo(1, random.Random(0)).pick([7]), 0)


class TestHashRing(unittest.TestCase):
    KEYS = tuple(f"user-{i}" for i in range(20_000))

    def test_empty_ring_and_bad_membership(self):
        ring = HashRing()
        with self.assertRaises(LookupError):
            ring.node_for("x")
        ring.add("a")
        with self.assertRaises(ValueError):
            ring.add("a")
        with self.assertRaises(KeyError):
            ring.remove("b")
        self.assertEqual(ring.node_for("anything"), "a")

    def test_points_stay_sorted_and_counted(self):
        ring = HashRing(["a", "b", "c"], vnodes=50)
        self.assertEqual(len(ring.points), 150)
        self.assertEqual(ring.points, sorted(ring.points))
        ring.remove("b")
        self.assertEqual(len(ring.points), 100)
        self.assertEqual(ring.nodes(), ["a", "c"])
        self.assertEqual(ring.points, sorted(ring.points))

    def test_virtual_nodes_spread_keys(self):
        ring = HashRing([f"cache-{i}" for i in range(5)], vnodes=200)
        share = {}
        for k in self.KEYS:
            node = ring.node_for(k)
            share[node] = share.get(node, 0) + 1
        for node, count in share.items():
            self.assertAlmostEqual(count / len(self.KEYS), 0.2, delta=0.05, msg=node)

    def test_adding_a_node_moves_only_its_share(self):
        ring = HashRing([f"cache-{i}" for i in range(5)], vnodes=200)
        before = {k: ring.node_for(k) for k in self.KEYS}
        ring.add("cache-5")
        moved = [k for k in self.KEYS if ring.node_for(k) != before[k]]
        # About 1/6 of the keys move, and every one of them moves to the new node.
        self.assertAlmostEqual(len(moved) / len(self.KEYS), 1 / 6, delta=0.05)
        self.assertTrue(all(ring.node_for(k) == "cache-5" for k in moved))

    def test_removing_a_node_moves_only_its_keys(self):
        ring = HashRing([f"cache-{i}" for i in range(5)], vnodes=200)
        before = {k: ring.node_for(k) for k in self.KEYS}
        ring.remove("cache-2")
        for k in self.KEYS:
            if before[k] != "cache-2":
                self.assertEqual(ring.node_for(k), before[k])
            else:
                self.assertNotEqual(ring.node_for(k), "cache-2")

    def test_wraps_past_the_top(self):
        ring = HashRing(["a", "b"], vnodes=3)
        top = max(ring.points)
        first = ring.owner[ring.points[0]]
        above = [k for k in self.KEYS if h64(k) > top]
        self.assertTrue(above)  # with only 6 points, many keys hash above the last one
        for k in above:
            self.assertEqual(ring.node_for(k), first)


class TestTailLatency(unittest.TestCase):
    """8 servers, one of them 10x slower (a noisy neighbour, a bad disk), 60 % load."""

    def run_all(self):
        slowdown = [1.0] * 7 + [10.0]
        capacity = 7 + 0.1  # requests per mean work time
        n = 30_000
        arrivals = poisson_arrivals(n, mean_gap=1000 / (0.6 * capacity), seed=11)
        rng = random.Random(12)
        work = [rng.expovariate(1 / 1000) for _ in range(n)]  # 1 ms of work on average
        out = {}
        for name, picker in (("rr", RoundRobin(8)), ("least", LeastOutstanding(8)),
                             ("p2c", PowerOfTwo(8, random.Random(13)))):
            lat, sent = run(picker, slowdown, arrivals, work)
            out[name] = (percentile(lat, 99), sent)
        return out

    def test_load_aware_pickers_avoid_the_slow_server(self):
        out = self.run_all()
        rr99, rr_sent = out["rr"]
        p2c99, p2c_sent = out["p2c"]
        least99, least_sent = out["least"]
        self.assertEqual(rr_sent[7], 30_000 // 8)  # round robin keeps feeding it
        self.assertLess(p2c_sent[7], rr_sent[7] / 2)
        self.assertLess(least_sent[7], rr_sent[7] / 2)
        # Its queue grows without bound under round robin: p99 explodes.
        self.assertGreater(rr99, 100 * p2c99)
        self.assertLess(least99, 10_000)  # under 10 ms
        # p2c only compares two servers: when the slow one is in the pair and not busier, it
        # still gets the request. Better than round robin by far, worse than a full scan.
        self.assertLess(p2c99, 50_000)
        self.assertLess(least99, p2c99)


if __name__ == "__main__":
    unittest.main()
