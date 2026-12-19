import random
import time
import unittest

from cache import LRUCache, jittered_ttl
from workload import zipf_keys


class FakeClock:
    def __init__(self):
        self.now = 1000.0

    def __call__(self):
        return self.now


class TestLRU(unittest.TestCase):
    def test_capacity_checked(self):
        with self.assertRaises(ValueError):
            LRUCache(0)

    def test_get_put_and_order(self):
        c = LRUCache(3)
        self.assertIsNone(c.get("a"))
        self.assertEqual(c.get("a", "dflt"), "dflt")
        for k in "abc":
            c.put(k, k.upper())
        self.assertEqual(c.keys(), ["c", "b", "a"])
        self.assertEqual(c.get("a"), "A")  # a becomes the most recent
        self.assertEqual(c.keys(), ["a", "c", "b"])
        c.put("b", "B2")  # update moves to the front too
        self.assertEqual(c.keys(), ["b", "a", "c"])
        self.assertEqual(len(c), 3)

    def test_evicts_least_recently_used(self):
        c = LRUCache(2)
        c.put("a", 1)
        c.put("b", 2)
        c.get("a")
        c.put("c", 3)  # b is the least recently used
        self.assertIsNone(c.get("b"))
        self.assertEqual((c.get("a"), c.get("c")), (1, 3))
        self.assertEqual(c.stats["evicted"], 1)
        self.assertEqual(len(c), 2)

    def test_delete(self):
        c = LRUCache(2)
        c.put("a", 1)
        self.assertTrue(c.delete("a"))
        self.assertFalse(c.delete("a"))
        self.assertEqual((len(c), c.keys()), (0, []))
        c.put("b", 2)
        self.assertEqual(c.keys(), ["b"])

    def test_stats_and_hit_ratio(self):
        c = LRUCache(10)
        c.put("a", 1)
        c.get("a")
        c.get("a")
        c.get("x")
        self.assertEqual((c.stats["hits"], c.stats["misses"]), (2, 1))
        self.assertAlmostEqual(c.hit_ratio(), 2 / 3)

    def test_constant_time_operations(self):
        c = LRUCache(50_000)
        t0 = time.perf_counter()
        for i in range(150_000):
            c.put(i, i)
            c.get(i - 25_000)
        self.assertLess(time.perf_counter() - t0, 5.0)  # a list scan here would take minutes
        self.assertEqual(len(c), 50_000)


class TestTTL(unittest.TestCase):
    def test_entries_expire(self):
        clock = FakeClock()
        c = LRUCache(10, clock=clock)
        c.put("a", 1, ttl=10)
        c.put("b", 2)  # no ttl, no default: forever
        clock.now += 9.9
        self.assertEqual(c.get("a"), 1)
        clock.now += 0.1
        self.assertIsNone(c.get("a"))
        self.assertEqual(c.stats["expired"], 1)
        self.assertEqual(len(c), 1)  # removed on lookup
        clock.now += 10**6
        self.assertEqual(c.get("b"), 2)

    def test_default_ttl_and_refresh_on_put(self):
        clock = FakeClock()
        c = LRUCache(10, default_ttl=5, clock=clock)
        c.put("a", 1)
        clock.now += 4
        c.put("a", 2)  # a new write starts a new ttl
        clock.now += 4
        self.assertEqual(c.get("a"), 2)
        clock.now += 1
        self.assertIsNone(c.get("a"))


class TestCacheAside(unittest.TestCase):
    def test_loads_once_then_hits(self):
        calls = []
        c = LRUCache(10)

        def loader(k):
            calls.append(k)
            return k * 2
        self.assertEqual(c.get_or_load("ab", loader), "abab")
        self.assertEqual(c.get_or_load("ab", loader), "abab")
        self.assertEqual(calls, ["ab"])

    def test_errors_are_not_cached(self):
        c = LRUCache(10)

        def broken(k):
            raise ConnectionError("db down")
        with self.assertRaises(ConnectionError):
            c.get_or_load("a", broken)
        self.assertEqual(len(c), 0)
        self.assertEqual(c.get_or_load("a", lambda k: 1), 1)

    def test_negative_caching(self):
        clock = FakeClock()
        c = LRUCache(10, clock=clock)
        calls = []

        def find(k):
            calls.append(k)
        self.assertIsNone(c.get_or_load("nope", find))
        self.assertIsNone(c.get_or_load("nope", find))
        self.assertEqual(len(calls), 2)  # not cached without negative_ttl
        self.assertIsNone(c.get_or_load("gone", find, negative_ttl=30))
        self.assertIsNone(c.get_or_load("gone", find, negative_ttl=30))
        self.assertEqual(len(calls), 3)  # the second "gone" was a hit on a cached None
        clock.now += 30
        c.get_or_load("gone", find, negative_ttl=30)
        self.assertEqual(len(calls), 4)


class TestJitterAndWorkload(unittest.TestCase):
    def test_jittered_ttl(self):
        rng = random.Random(3)
        ttls = [jittered_ttl(60, 0.2, rng) for _ in range(5000)]
        self.assertTrue(all(48 <= t <= 72 for t in ttls))
        self.assertAlmostEqual(sum(ttls) / len(ttls), 60, delta=0.5)
        self.assertGreater(max(ttls) - min(ttls), 20)
        self.assertEqual(jittered_ttl(60, 0, rng), 60)
        for bad in (-0.1, 1, 2):
            with self.assertRaises(ValueError):
                jittered_ttl(60, bad, rng)

    def test_small_cache_big_hit_ratio_on_skewed_traffic(self):
        keys = zipf_keys(10_000, 1.0, 100_000, seed=5)
        c = LRUCache(1000)  # 10 % of the keys
        for k in keys:
            c.get_or_load(k, lambda k: k)
        self.assertGreater(c.hit_ratio(), 0.6)
        self.assertEqual(c.stats["hits"] + c.stats["misses"], 100_000)


if __name__ == "__main__":
    unittest.main()
