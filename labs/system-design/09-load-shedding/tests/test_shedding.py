import unittest

from shedding import AIMDLimit, CoDelQueue, FifoQueue
from sim import simulate


class FakeClock:
    def __init__(self, now=0.0):
        self.now = now

    def __call__(self):
        return self.now


class CoDelQueueTest(unittest.TestCase):
    def setUp(self):
        self.c = FakeClock()
        self.q = CoDelQueue(target=0.05, interval=0.5, clock=self.c)

    def test_fifo_order(self):
        for i in range(3):
            self.q.put(i)
        self.assertEqual([self.q.get(), self.q.get(), self.q.get(), self.q.get()],
                         [0, 1, 2, None])

    def test_a_queue_that_empties_gets_the_long_timeout(self):
        self.q.put("a")
        self.c.now = 0.4
        self.assertEqual(self.q.get(), "a")
        self.assertEqual(self.q.dropped, 0)

    def test_items_expire_after_the_long_timeout(self):
        self.q.put("a")
        self.q.put("b")
        self.c.now = 0.6
        self.assertIsNone(self.q.get())
        self.assertEqual(self.q.dropped, 2)

    def test_a_standing_queue_gets_the_short_timeout(self):
        self.q.put("x0")
        self.q.put("x1")            # deadlines 0.5: the queue was empty at 0
        self.c.now = 0.3
        self.assertEqual(self.q.get(), "x0")
        self.q.put("y")             # non-empty for only 0.3 s: deadline 0.8
        self.c.now = 0.55
        self.q.put("z")             # non-empty for 0.55 s, a standing queue: deadline 0.6
        self.c.now = 0.58
        self.assertEqual(self.q.get(), "y", "x1 expired at 0.5")
        self.c.now = 0.65
        self.assertIsNone(self.q.get(), "z had only target = 0.05 s")
        self.assertEqual(self.q.dropped, 2)

    def test_last_empty_follows_the_queue(self):
        self.c.now = 1.0
        self.assertIsNone(self.q.get())
        self.assertEqual(self.q.last_empty, 1.0)
        self.q.put("a")
        self.c.now = 1.3
        self.q.get()
        self.assertEqual(self.q.last_empty, 1.3, "taking the last item empties the queue")

    def test_putting_into_an_empty_queue_is_not_standing(self):
        self.c.now = 5.0  # last_empty is still 0.0, but the queue is empty now
        self.q.put("a")
        self.c.now = 5.3
        self.assertEqual(self.q.get(), "a")


class AIMDLimitTest(unittest.TestCase):
    def test_refuses_above_the_limit(self):
        lim = AIMDLimit(initial=3)
        self.assertEqual([lim.try_start() for _ in range(5)], [True, True, True, False, False])
        self.assertEqual((lim.inflight, lim.rejected), (3, 2))
        lim.finish(0.01)
        self.assertEqual(lim.inflight, 2)

    def test_grows_by_about_one_per_round(self):
        lim = AIMDLimit(initial=10)
        for _ in range(10):
            lim.try_start()
            lim.finish(0.01)
        self.assertGreater(lim.limit, 10.9)
        self.assertLess(lim.limit, 11.0)

    def test_slow_or_failed_cuts_by_backoff(self):
        lim = AIMDLimit(initial=10, backoff=0.9, latency_target=0.2)
        lim.try_start()
        lim.finish(0.5)
        self.assertAlmostEqual(lim.limit, 9.0)
        lim.try_start()
        lim.finish(0.01, ok=False)
        self.assertAlmostEqual(lim.limit, 8.1)

    def test_stays_within_bounds(self):
        lim = AIMDLimit(initial=2, min_limit=2, max_limit=3)
        for _ in range(50):
            lim.try_start()
            lim.finish(1.0)
        self.assertEqual(lim.limit, 2)
        for _ in range(50):
            lim.try_start()
            lim.finish(0.01)
        self.assertEqual(lim.limit, 3)


class OverloadTest(unittest.TestCase):
    def test_below_capacity_everything_is_served(self):
        for kw in ({}, {"make_queue": CoDelQueue}, {"limit": AIMDLimit()}):
            r = simulate(load=0.8, seconds=30, **kw)
            self.assertGreater(r["good"], 0.98 * r["offered"], kw)

    def test_fifo_collapses_at_120_percent(self):
        r = simulate(load=1.2, seconds=30, make_queue=FifoQueue)
        self.assertLess(r["goodput"], 30)
        self.assertGreater(r["wasted"], r["good"])

    def test_codel_keeps_goodput(self):
        r = simulate(load=1.2, seconds=30, make_queue=CoDelQueue)
        self.assertGreater(r["goodput"], 90)
        self.assertEqual(r["wasted"], 0)

    def test_aimd_keeps_goodput_and_latency(self):
        r = simulate(load=1.2, seconds=30, limit=AIMDLimit())
        self.assertGreater(r["goodput"], 90)
        self.assertLess(r["p99"], 0.5)


if __name__ == "__main__":
    unittest.main()
