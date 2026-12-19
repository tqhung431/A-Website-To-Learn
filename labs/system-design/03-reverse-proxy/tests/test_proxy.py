import asyncio
import random
import unittest

from backends import FakeBackend, closed_port
from httpmini import Request, fetch
from pool import Backend, Pool
from proxy import handle, serve

HOST = "127.0.0.1"


class ProxyCase(unittest.IsolatedAsyncioTestCase):
    async def asyncSetUp(self):
        self.servers = []

    async def asyncTearDown(self):
        for s in self.servers:
            s.close()
            await s.wait_closed()
        for f in getattr(self, "fakes", []):
            await f.stop()

    async def start(self, fakes, dead=0, check_every=None, timeout=1.0, **pool_kw):
        """Start fake backends (+ `dead` refused ports), a pool and a proxy on a free port."""
        self.fakes = [await f.start() for f in fakes]
        backends = [Backend(f.name, HOST, f.port) for f in self.fakes]
        backends += [Backend(f"dead{i}", HOST, closed_port()) for i in range(dead)]
        self.pool = Pool(backends, rng=random.Random(2), **pool_kw)
        server = await serve(self.pool, HOST, 0, timeout=timeout, check_every=check_every)
        self.servers.append(server)
        self.port = server.sockets[0].getsockname()[1]

    async def get(self, method="GET", target="/"):
        return await fetch(HOST, self.port, method, target)


class TestForwarding(ProxyCase):
    async def test_spreads_requests_and_adds_via(self):
        await self.start([FakeBackend("a"), FakeBackend("b")])
        bodies = []
        for _ in range(30):
            r = await self.get()
            self.assertEqual(r.status, 200)
            self.assertEqual(r.headers.get("via"), "lab-proxy")
            bodies.append(r.body)
        self.assertGreater(bodies.count(b"a\n"), 5)
        self.assertGreater(bodies.count(b"b\n"), 5)
        self.assertEqual(sum(f.requests for f in self.fakes), 30)

    async def test_concurrent_requests_all_answered(self):
        await self.start([FakeBackend("a", "slow", 0.05), FakeBackend("b", "slow", 0.05)])
        results = await asyncio.gather(*(self.get() for _ in range(40)))
        self.assertEqual({r.status for r in results}, {200})
        self.assertTrue(all(b.outstanding == 0 for b in self.pool.backends))

    async def test_retries_get_and_ejects_a_dead_backend(self):
        await self.start([FakeBackend("a")], dead=1, eject_after=3)
        statuses = [(await self.get()).status for _ in range(20)]
        self.assertEqual(statuses, [200] * 20)  # every failure on dead0 was retried on a
        self.assertFalse(self.pool.available(self.pool.by_name("dead0")))
        self.assertEqual(self.fakes[0].requests, 20)

    async def test_post_is_not_retried(self):
        await self.start([FakeBackend("x", "drop"), FakeBackend("y", "drop")], eject_after=99)
        self.assertEqual((await self.get("GET")).status, 502)
        self.assertEqual(sum(f.requests for f in self.fakes), 2)  # GET: tried both
        self.assertEqual((await self.get("POST")).status, 502)
        self.assertEqual(sum(f.requests for f in self.fakes), 3)  # POST: only once


class TestFailures(ProxyCase):
    async def test_timeout_gives_504(self):
        await self.start([FakeBackend("slow", "slow", 0.5)], timeout=0.1)
        loop = asyncio.get_running_loop()
        t0 = loop.time()
        self.assertEqual((await self.get()).status, 504)
        self.assertLess(loop.time() - t0, 0.4)

    async def test_5xx_is_passed_through_then_ejected(self):
        await self.start([FakeBackend("e", "error")], eject_after=3)
        statuses = [(await self.get()).status for _ in range(4)]
        self.assertEqual(statuses, [500, 500, 500, 503])
        self.assertEqual(self.fakes[0].requests, 3)

    async def test_no_backend_is_503(self):
        await self.start([FakeBackend("a")])
        self.pool.backends[0].down = True
        self.assertEqual((await self.get()).status, 503)
        self.assertEqual(self.fakes[0].requests, 0)


class TestHealthAndDrain(ProxyCase):
    async def test_active_checks_take_a_backend_out_and_back(self):
        bad = FakeBackend("bad", "error")
        await self.start([FakeBackend("good"), bad], check_every=0.05)
        await asyncio.sleep(0.15)
        self.assertTrue(self.pool.by_name("bad").down)
        bodies = {(await self.get()).body for _ in range(20)}
        self.assertEqual(bodies, {b"good\n"})
        self.assertEqual(bad.requests, 0)  # the checks found it before any user did
        bad.mode = "ok"
        await asyncio.sleep(0.15)
        self.assertFalse(self.pool.by_name("bad").down)
        self.assertGreater(bad.health_checks, 2)

    async def test_drain_lets_in_flight_finish(self):
        await self.start([FakeBackend("s", "slow", 0.3)])
        s = self.pool.backends[0]
        in_flight = asyncio.create_task(self.get())
        await asyncio.sleep(0.1)
        draining = asyncio.create_task(self.pool.drain(s))
        await asyncio.sleep(0.05)
        self.assertFalse(draining.done())
        self.assertEqual((await self.get()).status, 503)  # no NEW requests
        self.assertEqual((await in_flight).status, 200)  # the old one completes
        await asyncio.wait_for(draining, 1)


class TestHandleDirectly(unittest.IsolatedAsyncioTestCase):
    async def test_handle_without_a_server(self):
        self.assertEqual((await handle(Pool([]), Request("GET", "/"))).status, 503)
        pool = Pool([Backend("dead", HOST, closed_port())], eject_after=1)
        self.assertEqual((await handle(pool, Request("GET", "/"))).status, 502)
        self.assertFalse(pool.available(pool.backends[0]))


if __name__ == "__main__":
    unittest.main()
