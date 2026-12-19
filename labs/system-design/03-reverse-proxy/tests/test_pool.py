import asyncio
import random
import unittest

from pool import Backend, Pool


class FakeClock:
    def __init__(self):
        self.now = 100.0

    def __call__(self):
        return self.now


def make_pool(n=3, **kw):
    clock = FakeClock()
    backends = [Backend(f"b{i}", "127.0.0.1", 9000 + i) for i in range(n)]
    return Pool(backends, clock=clock, rng=random.Random(4), **kw), backends, clock


class TestPick(unittest.TestCase):
    def test_less_loaded_of_two(self):
        pool, (a, b), _ = make_pool(2)
        a.outstanding = 5
        self.assertEqual({pool.pick().name for _ in range(50)}, {"b1"})
        a.outstanding, b.outstanding = 0, 7
        self.assertEqual({pool.pick().name for _ in range(50)}, {"b0"})

    def test_spreads_when_idle(self):
        pool, backends, _ = make_pool(3)
        names = [pool.pick().name for _ in range(300)]
        for b in backends:
            self.assertGreater(names.count(b.name), 50)

    def test_exclude_and_none(self):
        pool, (a, b, c), _ = make_pool(3)
        self.assertEqual({pool.pick(exclude=[a, b]).name for _ in range(20)}, {"b2"})
        self.assertIsNone(pool.pick(exclude=[a, b, c]))
        self.assertIsNone(Pool([]).pick())

    def test_skips_down_draining_and_ejected(self):
        pool, (a, b, c), clock = make_pool(3)
        a.down = True
        b.draining = True
        self.assertEqual({pool.pick().name for _ in range(20)}, {"b2"})
        c.ejected_until = clock.now + 1
        self.assertIsNone(pool.pick())
        self.assertFalse(pool.available(c))
        clock.now += 1
        self.assertTrue(pool.available(c))


class TestPassiveEjection(unittest.TestCase):
    def test_consecutive_failures_eject(self):
        pool, (a, _, _), clock = make_pool(eject_after=3, eject_for=10.0)
        pool.report(a, False)
        pool.report(a, False)
        pool.report(a, True)  # a success in between: the count starts again
        pool.report(a, False)
        pool.report(a, False)
        self.assertTrue(pool.available(a))
        pool.report(a, False)
        self.assertFalse(pool.available(a))
        self.assertEqual(a.ejected_until, clock.now + 10.0)
        self.assertEqual(a.failures, 0)
        clock.now += 9.9
        self.assertFalse(pool.available(a))
        clock.now += 0.1
        self.assertTrue(pool.available(a))  # back in rotation, with a clean count
        pool.report(a, False)
        self.assertTrue(pool.available(a))


class TestActiveChecks(unittest.IsolatedAsyncioTestCase):
    async def test_check_all_marks_down_and_up(self):
        pool, (a, b, c), _ = make_pool(3)
        healthy = {"b0": True, "b1": False}

        async def probe(x):
            await asyncio.sleep(0.01)
            if x.name == "b2":
                raise ConnectionRefusedError()
            return healthy[x.name]

        await pool.check_all(probe)
        self.assertEqual([x.down for x in (a, b, c)], [False, True, True])
        healthy["b1"] = True
        await pool.check_all(probe)
        self.assertEqual([x.down for x in (a, b, c)], [False, False, True])

    async def test_probes_run_concurrently(self):
        pool, _, _ = make_pool(5)

        async def probe(x):
            await asyncio.sleep(0.1)
            return True

        loop = asyncio.get_running_loop()
        t0 = loop.time()
        await pool.check_all(probe)
        self.assertLess(loop.time() - t0, 0.3)  # 5 x 0.1 s one after the other would be 0.5 s

    async def test_passing_check_lifts_an_ejection(self):
        pool, (a, _, _), _ = make_pool(eject_after=1)
        pool.report(a, False)
        self.assertFalse(pool.available(a))

        async def probe(x):
            return True
        await pool.check_all(probe)
        self.assertTrue(pool.available(a))


class TestDrain(unittest.IsolatedAsyncioTestCase):
    async def test_drain_waits_for_in_flight(self):
        pool, (a, _), _ = make_pool(2)
        with pool.track(a):
            task = asyncio.create_task(pool.drain(a))
            await asyncio.sleep(0.05)
            self.assertFalse(task.done())
            self.assertEqual({pool.pick().name for _ in range(20)}, {"b1"})
        await asyncio.wait_for(task, 1)

    async def test_drain_idle_backend_returns_at_once(self):
        pool, (a, _), _ = make_pool(2)
        await asyncio.wait_for(pool.drain(a), 0.5)
        self.assertFalse(pool.available(a))


if __name__ == "__main__":
    unittest.main()
