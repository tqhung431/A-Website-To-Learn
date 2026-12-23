"""Lab 9.1: a URL shortener, put together from the parts of this track.

  POST /links  {"url": "https://..."}  ->  201 {"code": "...", "short": "http://host/code"}
  GET  /<code>                         ->  301 Location: <url>, or 404
  GET  /healthz, GET /metrics

IDs come from a Snowflake-style generator (time | worker | sequence: unique across workers
without coordination, roughly ordered by time); a code is the id in base 62. Links live in
sqlite3, popular ones in an LRU cache; creating links is rate limited per client.
"""
import asyncio
import json
import sqlite3
import time
import urllib.parse  # noqa: F401 (used by the code you write)

from httpmini import HttpError, Response, close, encode_response, error, read_request
from parts import LRU, Limiters, Metrics

ALPHABET = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz"
EPOCH_MS = 1_704_067_200_000  # 2024-01-01T00:00:00Z: the ids count from here
WORKER_BITS, SEQUENCE_BITS = 10, 12
MAX_URL = 2048


def encode62(n):
    """Non-negative int -> base 62 string with ALPHABET ('0' for 0)."""
    # TODO: Repeated divmod(n, 62), digits in reverse; 0 is "0". Negative: ValueError.
    raise NotImplementedError("encode62")


def decode62(s):
    """The inverse of encode62. ValueError for an empty string or a character outside
    ALPHABET."""
    # TODO: n = n * 62 + ALPHABET.index(c) for each character; check each character first.
    raise NotImplementedError("decode62")


class ClockMovedBackwards(Exception):
    pass


class Snowflake:
    """64-bit ids: 41 bits of milliseconds since EPOCH_MS, 10 bits of worker id, 12 bits of
    sequence (4096 ids per millisecond per worker)."""

    def __init__(self, worker, clock=time.time):
        """Given."""
        if not 0 <= worker < 1 << WORKER_BITS:
            raise ValueError("worker id out of range")
        self.worker = worker
        self.clock = clock
        self.last_ms = -1
        self.sequence = 0

    def _now_ms(self):
        """Given."""
        return int(self.clock() * 1000) - EPOCH_MS

    def next_id(self):
        """A new id, larger than every id this generator returned before."""
        # TODO: ms = _now_ms(). ms < last_ms: raise ClockMovedBackwards. Same ms: sequence + 1;
        # TODO: if that reaches 4096, call _now_ms() until it moves past last_ms, sequence 0.
        # TODO: New ms: sequence = 0. last_ms = ms; return ms << 22 | worker << 12 | sequence.
        raise NotImplementedError("next_id")


class Store:
    """Given: the links table in sqlite3."""

    def __init__(self, path=":memory:"):
        self.db = sqlite3.connect(path, isolation_level=None)
        self.db.execute("CREATE TABLE IF NOT EXISTS links"
                        " (id INTEGER PRIMARY KEY, url TEXT NOT NULL, created REAL NOT NULL)")
        self.reads = 0

    def insert(self, link_id, url):
        self.db.execute("INSERT INTO links VALUES (?, ?, ?)", (link_id, url, time.time()))

    def get(self, link_id):
        self.reads += 1
        row = self.db.execute("SELECT url FROM links WHERE id = ?", (link_id,)).fetchone()
        return row[0] if row else None


class RateLimited(Exception):
    def __init__(self, retry_after):
        super().__init__(f"retry after {retry_after:.2f} s")
        self.retry_after = retry_after


MISSING = object()  # cached "no such code" (negative caching, Lab 2.1)


class Shortener:
    def __init__(self, store=None, worker=1, cache_size=10_000, create_rate=5, create_burst=20,
                 clock=time.monotonic):
        """Given."""
        self.store = store or Store()
        self.ids = Snowflake(worker)
        self.cache = LRU(cache_size)
        self.limits = Limiters(create_rate, create_burst, clock=clock)
        self.metrics = Metrics()

    def create(self, url, client):
        """Store a new link and return its code. ValueError for a URL that is not http(s)
        with a host, or longer than MAX_URL; RateLimited when `client` creates too fast."""
        # TODO: Validate with urllib.parse.urlsplit (scheme http/https, a netloc) and the length.
        # TODO: bucket = limits.bucket(client); not try_acquire() -> metrics "rate_limited",
        # TODO: raise RateLimited(bucket.retry_after()). Then id = ids.next_id(), store.insert,
        # TODO: code = encode62(id), cache.put(code, url), metrics "created"; return code.
        raise NotImplementedError("create")

    def resolve(self, code):
        """The URL for `code`, or None. Cache first (hits and misses counted in metrics as
        cache_hit / cache_miss); a code that does not decode is None without a lookup;
        an unknown code is cached as MISSING. A code too large to be an id (>= 2**63) is
        None without a lookup too: sqlite3 cannot even look it up."""
        # TODO: decode62 (ValueError, or an id >= 2**63 -> None). cache.get(code): a hit returns
        # TODO: the URL (None for MISSING). A miss: store.get(id), cache.put(code, url or
        # TODO: MISSING), return url.
        raise NotImplementedError("resolve")


def json_response(status, obj, headers=None):
    """Given."""
    return Response(status, {"content-type": "application/json", **(headers or {})},
                    (json.dumps(obj) + "\n").encode())


def handle(svc, req, client):
    """Given: route one request. `client` is the rate-limit key."""
    path = req.target.split("?", 1)[0]
    if req.method == "POST" and path == "/links":
        try:
            url = json.loads(req.body or b"{}").get("url")
            code = svc.create(url, client)
        except (ValueError, AttributeError) as e:
            return json_response(400, {"error": str(e)})
        except RateLimited as e:
            return json_response(429, {"error": "too many links"},
                                 {"retry-after": str(max(1, round(e.retry_after)))})
        host = req.headers.get("host", "localhost")
        return json_response(201, {"code": code, "short": f"http://{host}/{code}"})
    if req.method != "GET":
        return error(405, "Method Not Allowed")
    if path == "/healthz":
        return Response(200, {"content-type": "text/plain"}, b"ok\n")
    if path == "/metrics":
        return Response(200, {"content-type": "text/plain"}, svc.metrics.render().encode())
    url = svc.resolve(path.lstrip("/"))
    if url is None:
        return error(404, "Not Found")
    return Response(301, {"location": url, "cache-control": "max-age=3600"}, b"")


async def serve(svc, host="127.0.0.1", port=0):
    """Given: one request per connection. The client key is the X-Client-Id header (an API
    key, in a real service) or else the peer address."""
    async def client(reader, writer):
        start = time.perf_counter()
        try:
            try:
                req = await read_request(reader)
            except HttpError:
                resp = error(400, "Bad Request")
            else:
                key = req.headers.get("x-client-id") or writer.get_extra_info("peername")[0]
                try:
                    resp = handle(svc, req, key)
                except Exception:  # noqa: BLE001 (a bug must cost one request, not the server)
                    svc.metrics.inc("errors")
                    resp = error(500, "Internal Server Error")
            svc.metrics.inc(f"http_{resp.status}")
            writer.write(encode_response(resp))
            await writer.drain()
        except OSError:
            pass
        finally:
            svc.metrics.observe(time.perf_counter() - start)
            await close(writer)
    return await asyncio.start_server(client, host, port)
