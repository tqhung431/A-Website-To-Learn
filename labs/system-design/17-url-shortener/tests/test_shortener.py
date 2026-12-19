import asyncio
import json
import unittest

from httpmini import fetch
from shortener import (
    ALPHABET,
    EPOCH_MS,
    ClockMovedBackwards,
    RateLimited,
    Shortener,
    Snowflake,
    decode62,
    encode62,
    serve,
)


class Base62Test(unittest.TestCase):
    def test_known_values(self):
        self.assertEqual([encode62(n) for n in (0, 9, 10, 61, 62, 3843, 3844)],
                         ["0", "9", "A", "z", "10", "zz", "100"])

    def test_round_trip(self):
        for n in (0, 1, 61, 62, 10**6, 2**63 - 1):
            self.assertEqual(decode62(encode62(n)), n)

    def test_bad_input(self):
        for s in ("", "ab-c", "é", "a b"):
            with self.assertRaises(ValueError):
                decode62(s)
        with self.assertRaises(ValueError):
            encode62(-1)
        self.assertEqual(len(ALPHABET), 62)


class FakeClock:
    def __init__(self, ms):
        self.ms = ms
        self.calls = 0
        self.step_every = None  # advance 1 ms every N calls, to end a busy wait

    def __call__(self):
        self.calls += 1
        if self.step_every and self.calls % self.step_every == 0:
            self.ms += 1
        return self.ms / 1000


class SnowflakeTest(unittest.TestCase):
    def test_layout(self):
        c = FakeClock(EPOCH_MS + 5)
        i = Snowflake(worker=3, clock=c).next_id()
        self.assertEqual((i >> 22, (i >> 12) & 1023, i & 4095), (5, 3, 0))

    def test_same_millisecond_counts_up(self):
        c = FakeClock(EPOCH_MS + 100)
        g = Snowflake(worker=1, clock=c)
        ids = [g.next_id() for _ in range(5)]
        self.assertEqual([i & 4095 for i in ids], [0, 1, 2, 3, 4])
        c.ms += 1
        self.assertEqual(g.next_id() & 4095, 0, "a new millisecond starts the sequence again")

    def test_sequence_overflow_waits_for_the_next_millisecond(self):
        c = FakeClock(EPOCH_MS + 100)
        g = Snowflake(worker=1, clock=c)
        ids = [g.next_id() for _ in range(4096)]
        c.step_every = 50
        nxt = g.next_id()
        self.assertEqual(nxt >> 22, 101)
        self.assertEqual(len(set(ids + [nxt])), 4097)
        self.assertEqual(sorted(ids + [nxt]), ids + [nxt])

    def test_workers_never_collide(self):
        c = FakeClock(EPOCH_MS + 7)
        a, b = Snowflake(1, clock=c), Snowflake(2, clock=c)
        self.assertNotEqual(a.next_id(), b.next_id())

    def test_clock_going_back_is_refused(self):
        c = FakeClock(EPOCH_MS + 100)
        g = Snowflake(worker=1, clock=c)
        g.next_id()
        c.ms -= 5
        with self.assertRaises(ClockMovedBackwards):
            g.next_id()


class ShortenerTest(unittest.TestCase):
    def setUp(self):
        self.now = 0.0
        self.svc = Shortener(cache_size=2, create_rate=1, create_burst=3, clock=lambda: self.now)

    def test_create_and_resolve(self):
        code = self.svc.create("https://example.com/a", "me")
        self.assertEqual(self.svc.resolve(code), "https://example.com/a")
        self.assertEqual(self.svc.metrics.counters["cache_hit"], 1)

    def test_cache_miss_goes_to_the_store_once(self):
        codes = [self.svc.create(f"https://e.com/{i}", "me") for i in range(3)]  # cache holds 2
        self.assertEqual(self.svc.resolve(codes[0]), "https://e.com/0")
        self.assertEqual(self.svc.resolve(codes[0]), "https://e.com/0")
        self.assertEqual(self.svc.store.reads, 1)
        self.assertEqual(self.svc.metrics.counters["cache_miss"], 1)

    def test_unknown_codes(self):
        self.assertIsNone(self.svc.resolve("nope"))
        self.assertIsNone(self.svc.resolve("nope"))
        self.assertEqual(self.svc.store.reads, 1, "the miss is cached")
        self.assertIsNone(self.svc.resolve("not-base62!"))
        self.assertIsNone(self.svc.resolve("z" * 20), "too large for a 64-bit id")
        self.assertEqual(self.svc.store.reads, 1)

    def test_invalid_urls(self):
        for url in ("ftp://e.com/x", "https://", "not a url", "https://e.com/" + "a" * 2048, None):
            with self.assertRaises(ValueError):
                self.svc.create(url, "me")
        self.assertEqual(self.svc.metrics.counters["created"], 0)

    def test_rate_limit_per_client(self):
        for _ in range(3):
            self.svc.create("https://e.com/x", "me")
        with self.assertRaises(RateLimited) as cm:
            self.svc.create("https://e.com/x", "me")
        self.assertAlmostEqual(cm.exception.retry_after, 1.0)
        self.svc.create("https://e.com/x", "someone else")
        self.now = 1.0
        self.svc.create("https://e.com/x", "me")


class HttpTest(unittest.TestCase):
    def test_end_to_end(self):
        asyncio.run(self.scenario())

    async def scenario(self):
        svc = Shortener(create_rate=1, create_burst=1)
        server = await serve(svc)
        port = server.sockets[0].getsockname()[1]
        try:
            body = json.dumps({"url": "https://example.com/x"}).encode()
            r = await fetch("127.0.0.1", port, "POST", "/links", body)
            self.assertEqual(r.status, 201)
            code = json.loads(r.body)["code"]
            self.assertTrue(json.loads(r.body)["short"].endswith("/" + code))
            r = await fetch("127.0.0.1", port, "GET", "/" + code)
            self.assertEqual((r.status, r.headers["location"]), (301, "https://example.com/x"))
            self.assertEqual((await fetch("127.0.0.1", port, "GET", "/zzz")).status, 404)
            r = await fetch("127.0.0.1", port, "POST", "/links", body)
            self.assertEqual(r.status, 429)
            self.assertIn("retry-after", r.headers)
            r = await fetch("127.0.0.1", port, "POST", "/links", b'{"url": "nope"}',
                            headers={"x-client-id": "other"})
            self.assertEqual(r.status, 400)
            metrics = (await fetch("127.0.0.1", port, "GET", "/metrics")).body.decode()
            self.assertIn("created 1", metrics)
            self.assertIn("http_301 1", metrics)
        finally:
            server.close()
            await server.wait_closed()


if __name__ == "__main__":
    unittest.main()
