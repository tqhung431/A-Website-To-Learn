import asyncio
import unittest

from breaker import CLOSED, HALF_OPEN, OPEN, Bulkhead, CircuitBreaker, CircuitOpen, Rejected


class FakeClock:
    def __init__(self):
        self.now = 0.0

    def __call__(self):
        return self.now


def breaker(**kw):
    clock = FakeClock()
    args = {"failure_rate": 0.5, "window": 10, "min_calls": 4, "open_for": 30, "trial_calls": 2, "clock": clock}
    args.update(kw)
    return CircuitBreaker(**args), clock


def feed(b, outcomes):
    for ok in outcomes:
        if b.allow():
            b.record(ok)


class TestClosed(unittest.TestCase):
    def test_needs_min_calls(self):
        b, _ = breaker()
        feed(b, [False, False, False])  # 100 % failures, but only 3 calls
        self.assertEqual(b.state, CLOSED)
        feed(b, [False])
        self.assertEqual(b.state, OPEN)

    def test_trips_on_the_rate_over_the_window(self):
        b, _ = breaker()
        feed(b, [True] * 10 + [False] * 4)  # window of 10: 6 ok, 4 failed = 40 %
        self.assertEqual(b.state, CLOSED)
        feed(b, [False])  # 5 of 10
        self.assertEqual(b.state, OPEN)

    def test_old_failures_leave_the_window(self):
        b, _ = breaker()
        feed(b, [True] * 5 + [False] * 3 + [True] * 10)  # 3 of 8 never trips; then they age out
        self.assertEqual(b.state, CLOSED)
        feed(b, [False] * 4)  # 4 of the last 10
        self.assertEqual(b.state, CLOSED)


class TestOpenAndHalfOpen(unittest.TestCase):
    def tripped(self):
        b, clock = breaker()
        feed(b, [False] * 4)
        self.assertEqual(b.state, OPEN)
        return b, clock

    def test_open_refuses_until_the_timeout(self):
        b, clock = self.tripped()
        self.assertFalse(b.allow())
        clock.now += 29.9
        self.assertFalse(b.allow())
        clock.now += 0.1
        self.assertTrue(b.allow())
        self.assertEqual(b.state, HALF_OPEN)

    def test_half_open_lets_only_the_trials_through(self):
        b, clock = self.tripped()
        clock.now += 30
        self.assertEqual([b.allow() for _ in range(4)], [True, True, False, False])

    def test_trials_succeed_and_close(self):
        b, clock = self.tripped()
        clock.now += 30
        b.allow(), b.allow()
        b.record(True)
        self.assertEqual(b.state, HALF_OPEN)
        b.record(True)
        self.assertEqual(b.state, CLOSED)
        self.assertEqual(len(b.results), 0)  # a fresh start
        self.assertTrue(b.allow())

    def test_a_failed_trial_reopens_for_a_full_period(self):
        b, clock = self.tripped()
        clock.now += 30
        b.allow()
        b.record(False)
        self.assertEqual(b.state, OPEN)
        clock.now += 29
        self.assertFalse(b.allow())
        self.assertEqual([s for _, s in b.transitions], [OPEN, HALF_OPEN, OPEN])

    def test_late_results_while_open_are_ignored(self):
        b, _ = self.tripped()
        b.record(True)
        b.record(False)
        self.assertEqual(b.state, OPEN)


class TestCall(unittest.IsolatedAsyncioTestCase):
    async def test_call_records_and_fails_fast(self):
        b, _ = breaker()
        calls = 0

        async def down():
            nonlocal calls
            calls += 1
            raise ConnectionError("refused")
        for _ in range(4):
            with self.assertRaises(ConnectionError):
                await b.call(down)
        for _ in range(100):
            with self.assertRaises(CircuitOpen):
                await b.call(down)
        self.assertEqual(calls, 4)  # 100 calls failed fast, without touching the dependency

        async def up():
            return "ok"
        self.assertEqual(await breaker()[0].call(up), "ok")


class TestBulkhead(unittest.IsolatedAsyncioTestCase):
    async def test_limits_concurrency_and_rejects_overflow(self):
        bh = Bulkhead(max_concurrent=2, max_waiting=1)
        peak = 0

        async def work():
            nonlocal peak
            async with bh:
                peak = max(peak, bh.running)
                await asyncio.sleep(0.05)
                return "done"
        results = await asyncio.gather(*(work() for _ in range(5)), return_exceptions=True)
        self.assertEqual(results.count("done"), 3)  # 2 running + 1 waiting
        self.assertEqual(sum(isinstance(r, Rejected) for r in results), 2)
        self.assertEqual(peak, 2)
        self.assertEqual((bh.running, bh.waiting), (0, 0))

    async def test_slot_is_freed_on_error(self):
        bh = Bulkhead(1)
        with self.assertRaises(KeyError):
            async with bh:
                raise KeyError("x")
        async with bh:
            self.assertEqual(bh.running, 1)

    async def test_cancelled_waiter_is_not_counted(self):
        bh = Bulkhead(1, max_waiting=1)
        hold = asyncio.Event()

        async def holder():
            async with bh:
                await hold.wait()
        h = asyncio.create_task(holder())
        await asyncio.sleep(0)
        w = asyncio.create_task(bh.__aenter__())
        await asyncio.sleep(0.01)
        self.assertEqual((bh.running, bh.waiting), (1, 1))  # a waiter is not running yet
        w.cancel()
        await asyncio.sleep(0.01)
        self.assertEqual((bh.running, bh.waiting), (1, 0))
        hold.set()
        await h
        async with bh:
            pass


if __name__ == "__main__":
    unittest.main()
