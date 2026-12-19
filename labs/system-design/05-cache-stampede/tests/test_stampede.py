import asyncio
import random
import unittest

from stampede import RefreshingCache, SingleFlight, xfetch


class FixedRng:
    def __init__(self, value):
        self.value = value

    def random(self):
        return self.value


class FakeClock:
    def __init__(self):
        self.now = 0.0

    def __call__(self):
        return self.now


class TestSingleFlight(unittest.IsolatedAsyncioTestCase):
    async def test_concurrent_callers_share_one_call(self):
        sf = SingleFlight()
        calls = 0

        async def load():
            nonlocal calls
            calls += 1
            await asyncio.sleep(0.05)
            return "v"
        results = await asyncio.gather(*(sf.do("k", load) for _ in range(100)))
        self.assertEqual(results, ["v"] * 100)
        self.assertEqual((calls, sf.started), (1, 1))
        self.assertEqual(sf.calls, {})  # forgotten once done
        await sf.do("k", load)
        self.assertEqual(calls, 2)  # a later call loads again

    async def test_keys_are_independent(self):
        sf = SingleFlight()

        async def load(x):
            await asyncio.sleep(0.1)
            return x
        loop = asyncio.get_running_loop()
        t0 = loop.time()
        got = await asyncio.gather(*(sf.do(k, lambda k=k: load(k)) for k in "abc"))
        self.assertEqual(got, ["a", "b", "c"])
        self.assertLess(loop.time() - t0, 0.25)  # in parallel, not one after another

    async def test_errors_reach_every_caller_and_are_not_kept(self):
        sf = SingleFlight()

        async def broken():
            await asyncio.sleep(0.02)
            raise ConnectionError("db down")
        results = await asyncio.gather(*(sf.do("k", broken) for _ in range(10)),
                                       return_exceptions=True)
        self.assertTrue(all(isinstance(r, ConnectionError) for r in results))
        self.assertEqual(sf.started, 1)

        async def ok():
            return 1
        self.assertEqual(await sf.do("k", ok), 1)

    async def test_cancelling_one_caller_does_not_cancel_the_call(self):
        sf = SingleFlight()

        async def load():
            await asyncio.sleep(0.1)
            return "done"
        first = asyncio.create_task(sf.do("k", load))
        second = asyncio.create_task(sf.do("k", load))
        await asyncio.sleep(0.02)
        first.cancel()
        self.assertEqual(await second, "done")
        with self.assertRaises(asyncio.CancelledError):
            await first


class TestXFetch(unittest.TestCase):
    def test_fixed_draws(self):
        # U = 1/e: -ln(U) = 1, so refresh iff now + delta * beta >= expires.
        u = FixedRng(1 - 1 / 2.718281828459045)
        self.assertFalse(xfetch(now=90, expires=100, delta=5, beta=1, rng=u))
        self.assertTrue(xfetch(now=95, expires=100, delta=5, beta=1, rng=u))
        self.assertTrue(xfetch(now=90, expires=100, delta=5, beta=2, rng=u))
        self.assertTrue(xfetch(now=100, expires=100, delta=0, beta=1, rng=FixedRng(0.0)))

    def test_more_likely_near_expiry(self):
        rng = random.Random(1)

        def rate(now):
            return sum(xfetch(now, 100, 2, 1, rng) for _ in range(20_000)) / 20_000
        far, mid, near = rate(80), rate(97), rate(99.5)
        self.assertLess(far, 0.001)
        self.assertLess(far, mid)
        self.assertLess(mid, near)
        self.assertAlmostEqual(mid, 0.223, delta=0.02)  # e^(-3/2)
        self.assertGreater(near, 0.7)


class TestRefreshingCache(unittest.IsolatedAsyncioTestCase):
    def make(self, rng_value=0.0):
        clock = FakeClock()
        calls = []

        async def loader(key):
            calls.append(key)
            await asyncio.sleep(0.02)
            clock.now += 2  # every load "takes" 2 seconds of cache time
            return f"{key}#{len(calls)}"
        return RefreshingCache(loader, ttl=60, clock=clock, rng=FixedRng(rng_value)), clock, calls

    async def test_cold_key_loads_once(self):
        cache, _, calls = self.make()
        got = await asyncio.gather(*(cache.get("a") for _ in range(50)))
        self.assertEqual(got, ["a#1"] * 50)
        self.assertEqual(calls, ["a"])
        self.assertEqual(await cache.get("a"), "a#1")  # fresh: no load
        self.assertEqual(calls, ["a"])

    async def test_expired_key_reloads_once(self):
        cache, clock, calls = self.make()
        await cache.get("a")
        clock.now += 61
        got = await asyncio.gather(*(cache.get("a") for _ in range(50)))
        self.assertEqual(got, ["a#2"] * 50)
        self.assertEqual(len(calls), 2)

    async def test_early_refresh_returns_the_old_value_at_once(self):
        cache, clock, calls = self.make(rng_value=0.99)  # -ln(0.01) = 4.6: refresh within ~9 s
        await cache.get("a")  # entry expires at 62, delta 2
        clock.now = 55
        got = await asyncio.gather(*(cache.get("a") for _ in range(20)))
        self.assertEqual(got, ["a#1"] * 20)  # nobody waited
        await asyncio.sleep(0.1)  # the background refresh finishes
        self.assertEqual(len(calls), 2)  # ...and ran once
        self.assertEqual(cache.background, set())
        self.assertEqual(await cache.get("a"), "a#2")

    async def test_no_early_refresh_far_from_expiry(self):
        cache, clock, calls = self.make(rng_value=0.5)  # -ln(0.5) = 0.69
        await cache.get("a")
        clock.now = 30
        await cache.get("a")
        await asyncio.sleep(0.05)
        self.assertEqual(len(calls), 1)


if __name__ == "__main__":
    unittest.main()
