import math
import unittest

from limiter import FixedWindow, KeyedLimiter, SlidingWindowCounter, TokenBucket


class FakeClock:
    def __init__(self, now=0.0):
        self.now = now

    def __call__(self):
        return self.now


def burst(limiter, n):
    return sum(limiter.allow() for _ in range(n))


class FixedWindowTest(unittest.TestCase):
    def test_lets_twice_the_limit_through_around_a_boundary(self):
        c = FakeClock(0.99)
        w = FixedWindow(10, clock=c)
        self.assertEqual(burst(w, 20), 10)
        c.now = 1.0
        self.assertEqual(burst(w, 20), 10)  # 20 in 10 ms: the weakness the others fix


class SlidingWindowTest(unittest.TestCase):
    def test_limit_within_one_window(self):
        c = FakeClock(0.5)
        s = SlidingWindowCounter(10, clock=c)
        self.assertEqual(burst(s, 15), 10)

    def test_no_burst_across_the_boundary(self):
        c = FakeClock(0.99)
        s = SlidingWindowCounter(10, clock=c)
        self.assertEqual(burst(s, 10), 10)
        c.now = 1.0
        self.assertEqual(burst(s, 10), 0)

    def test_previous_window_is_weighted_by_overlap(self):
        c = FakeClock(0.5)
        s = SlidingWindowCounter(10, clock=c)
        burst(s, 10)
        c.now = 1.5  # half of the previous window still overlaps: estimate 5
        self.assertAlmostEqual(s.estimate(), 5.0)
        self.assertEqual(burst(s, 10), 5)
        c.now = 1.75  # 10 * 0.25 + 5 = 7.5
        self.assertAlmostEqual(s.estimate(), 7.5)
        self.assertEqual(burst(s, 10), 2)

    def test_skipped_windows_forget_everything(self):
        c = FakeClock(0.5)
        s = SlidingWindowCounter(10, clock=c)
        burst(s, 10)
        c.now = 3.1
        self.assertAlmostEqual(s.estimate(), 0.0)
        self.assertEqual(burst(s, 20), 10)

    def test_refused_requests_are_not_counted(self):
        c = FakeClock(0.5)
        s = SlidingWindowCounter(10, clock=c)
        burst(s, 1000)
        self.assertEqual(s.current_count, 10)
        c.now = 1.9  # 10 * 0.1 = 1 left from the previous window
        self.assertEqual(burst(s, 20), 9)


class TokenBucketTest(unittest.TestCase):
    def test_starts_full_and_then_refuses(self):
        c = FakeClock()
        b = TokenBucket(rate=10, burst=5, clock=c)
        self.assertEqual(sum(b.try_acquire() for _ in range(8)), 5)

    def test_refills_at_rate(self):
        c = FakeClock()
        b = TokenBucket(rate=10, burst=5, clock=c)
        for _ in range(5):
            b.try_acquire()
        c.now = 0.25  # 2.5 tokens
        self.assertEqual(sum(b.try_acquire() for _ in range(5)), 2)

    def test_small_steps_add_up(self):
        c = FakeClock()
        b = TokenBucket(rate=1, burst=1, clock=c)
        self.assertTrue(b.try_acquire())
        for _ in range(10):
            c.now += 0.1
            b._refill()
        self.assertTrue(b.try_acquire(), "0.1 * 10 must count as one whole token")

    def test_capped_at_burst(self):
        c = FakeClock()
        b = TokenBucket(rate=10, burst=5, clock=c)
        c.now = 3600
        self.assertEqual(sum(b.try_acquire() for _ in range(100)), 5)

    def test_refusal_takes_nothing(self):
        c = FakeClock()
        b = TokenBucket(rate=10, burst=5, clock=c)
        self.assertFalse(b.try_acquire(3) and b.try_acquire(3))
        self.assertAlmostEqual(b.tokens, 2.0)

    def test_cost_above_burst_never_passes(self):
        c = FakeClock()
        b = TokenBucket(rate=10, burst=5, clock=c)
        self.assertFalse(b.try_acquire(6))
        self.assertEqual(b.retry_after(6), math.inf)

    def test_retry_after(self):
        c = FakeClock()
        b = TokenBucket(rate=10, burst=5, clock=c)
        self.assertEqual(b.retry_after(), 0.0)
        for _ in range(5):
            b.try_acquire()
        self.assertAlmostEqual(b.retry_after(), 0.1)
        self.assertAlmostEqual(b.retry_after(3), 0.3)
        c.now = b.retry_after(3)
        self.assertTrue(b.try_acquire(3))


class KeyedLimiterTest(unittest.TestCase):
    def test_keys_are_independent(self):
        c = FakeClock()
        k = KeyedLimiter(lambda: TokenBucket(rate=1, burst=3, clock=c))
        self.assertEqual(sum(k.allow("heavy") for _ in range(100)), 3)
        self.assertEqual(sum(k.allow("light") for _ in range(3)), 3)

    def test_memory_is_bounded_and_lru(self):
        c = FakeClock(0.5)
        k = KeyedLimiter(lambda: SlidingWindowCounter(1, clock=c), max_keys=2)
        self.assertTrue(k.allow("a"))
        self.assertTrue(k.allow("b"))
        self.assertFalse(k.allow("a"))  # a is now the most recently used
        self.assertTrue(k.allow("c"))   # drops b
        self.assertEqual(list(k.limiters), ["a", "c"])
        self.assertEqual(k.dropped, 1)
        self.assertFalse(k.allow("a"), "a was kept, with its count")
        self.assertTrue(k.allow("b"), "b was dropped and starts fresh")


if __name__ == "__main__":
    unittest.main()
