import asyncio
import random
import unittest

from retry import RetryBudget, RetryPolicy, backoff_delay, retry_call
from storm import amplification, simulate, success_rate


class FakeClock:
    def __init__(self):
        self.now = 0.0

    def __call__(self):
        return self.now


class TestBackoff(unittest.TestCase):
    def test_exponential_ceiling(self):
        rng = random.Random(0)
        got = [backoff_delay(a, 0.1, 2.0, rng, "none") for a in range(1, 8)]
        self.assertEqual(got, [0.1, 0.2, 0.4, 0.8, 1.6, 2.0, 2.0])

    def test_full_and_equal_jitter(self):
        rng = random.Random(1)
        full = [backoff_delay(4, 0.1, 10, rng, "full") for _ in range(4000)]  # ceiling 0.8
        self.assertTrue(all(0 <= d <= 0.8 for d in full))
        self.assertAlmostEqual(sum(full) / len(full), 0.4, delta=0.02)
        equal = [backoff_delay(4, 0.1, 10, rng, "equal") for _ in range(4000)]
        self.assertTrue(all(0.4 <= d <= 0.8 for d in equal))
        self.assertAlmostEqual(sum(equal) / len(equal), 0.6, delta=0.02)

    def test_bad_arguments(self):
        rng = random.Random(0)
        with self.assertRaises(ValueError):
            backoff_delay(0, 0.1, 1, rng)
        with self.assertRaises(ValueError):
            backoff_delay(1, 0.1, 1, rng, "sometimes")


class TestBudget(unittest.TestCase):
    def test_starts_full_then_runs_out(self):
        b = RetryBudget(ratio=0.1, per_second=0, max_tokens=3, clock=FakeClock())
        self.assertEqual([b.try_withdraw() for _ in range(4)], [True, True, True, False])

    def test_requests_earn_retries(self):
        b = RetryBudget(ratio=0.1, per_second=0, max_tokens=5, clock=FakeClock())
        while b.try_withdraw():
            pass
        for _ in range(9):
            b.deposit()
        self.assertFalse(b.try_withdraw())  # 0.9 tokens
        b.deposit()
        self.assertTrue(b.try_withdraw())  # 10 requests earned 1 retry
        self.assertFalse(b.try_withdraw())

    def test_time_refills_up_to_the_cap(self):
        clock = FakeClock()
        b = RetryBudget(ratio=0.1, per_second=2, max_tokens=5, clock=clock)
        while b.try_withdraw():
            pass
        clock.now += 1
        self.assertEqual([b.try_withdraw() for _ in range(3)], [True, True, False])
        clock.now += 100
        for _ in range(1000):
            b.deposit()
        self.assertLessEqual(b.tokens, 5)
        clock.now += 100  # 100 idle seconds refill 200 tokens, but the cap is 5
        self.assertEqual(sum(b.try_withdraw() for _ in range(10)), 5)


class TestPolicy(unittest.TestCase):
    def test_attempts_are_capped(self):
        p = RetryPolicy(3, 0.1, 10, random.Random(0), "none")
        self.assertEqual([p.next_delay(n) for n in (1, 2, 3)], [0.1, 0.2, None])

    def test_budget_refuses_and_is_not_spent_when_attempts_are_used_up(self):
        clock = FakeClock()
        budget = RetryBudget(0.1, 0, 1, clock=clock)
        p = RetryPolicy(2, 0.1, 10, random.Random(0), "none", budget)
        self.assertIsNone(p.next_delay(2))  # no attempts left: no token spent
        self.assertEqual(budget.tokens, 1)
        self.assertEqual(p.next_delay(1), 0.1)
        self.assertIsNone(p.next_delay(1))  # budget empty


class TestRetryCall(unittest.IsolatedAsyncioTestCase):
    async def test_retries_then_succeeds(self):
        slept = []

        async def sleep(d):
            slept.append(d)
        calls = 0

        async def flaky():
            nonlocal calls
            calls += 1
            if calls < 3:
                raise ConnectionError("reset")
            return "ok"
        p = RetryPolicy(5, 0.1, 10, random.Random(0), "none")
        self.assertEqual(await retry_call(flaky, p, sleep), "ok")
        self.assertEqual((calls, slept), (3, [0.1, 0.2]))

    async def test_gives_up_with_the_last_error(self):
        async def sleep(d):
            pass
        calls = 0

        async def down():
            nonlocal calls
            calls += 1
            raise TimeoutError(f"try {calls}")
        p = RetryPolicy(3, 0.1, 10, random.Random(0))
        with self.assertRaisesRegex(TimeoutError, "try 3"):
            await retry_call(down, p, sleep)
        self.assertEqual(calls, 3)

    async def test_other_errors_are_not_retried(self):
        calls = 0

        async def bad_request():
            nonlocal calls
            calls += 1
            raise ValueError("400 Bad Request")

        async def sleep(d):
            pass
        with self.assertRaises(ValueError):
            await retry_call(bad_request, RetryPolicy(5, 0.1, 1, random.Random(0)), sleep)
        self.assertEqual(calls, 1)

    async def test_deposits_once_per_call(self):
        clock = FakeClock()
        budget = RetryBudget(0.5, 0, 10, clock=clock)
        budget.tokens = 0

        async def ok():
            return 1
        await retry_call(ok, RetryPolicy(3, 0.1, 1, random.Random(0), budget=budget), asyncio.sleep)
        self.assertEqual(budget.tokens, 0.5)


class TestRetryStorm(unittest.TestCase):
    """1000 requests/s, a server for 1200/s that is down from t = 10 s to t = 15 s."""

    def test_naive_retries_keep_the_server_down(self):
        r = simulate(lambda clock: RetryPolicy(4, 0.1, 2, random.Random(1), "full"))
        self.assertEqual(success_rate(r, 0, 10), 1.0)
        self.assertLess(success_rate(r, 30, 60), 0.2)  # 15 s after the outage: still down
        self.assertGreater(amplification(r, 30, 60), 3.5)

    def test_without_retries_it_recovers(self):
        r = simulate(lambda clock: RetryPolicy(1, 0.1, 2, random.Random(1)))
        self.assertEqual(success_rate(r, 16, 60), 1.0)

    def test_a_retry_budget_lets_it_recover(self):
        r = simulate(lambda clock: RetryPolicy(4, 0.1, 2, random.Random(1), "full",
                                               RetryBudget(0.1, 1, 10, clock=clock)))
        self.assertGreater(success_rate(r, 16, 60), 0.99)
        self.assertLess(amplification(r, 10, 15), 1.15)  # even during the outage


if __name__ == "__main__":
    unittest.main()
