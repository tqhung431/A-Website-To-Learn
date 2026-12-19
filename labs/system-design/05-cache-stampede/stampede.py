"""Lab 2.2: stopping a cache stampede.

When a popular entry expires, every request that misses at that moment would run the
same expensive load (a database query, a render) at the same time. Two defences:
- SingleFlight: concurrent misses for one key share ONE load (Go's singleflight,
  NGINX's proxy_cache_lock);
- early refresh: an entry is reloaded in the background a little before it expires,
  at a random moment that gets more likely as expiry approaches (the "XFetch"
  algorithm of Vattani, Chierichetti and Lowenstein, VLDB 2015).
"""
import asyncio  # noqa: F401 (used by the code you write)
import math  # noqa: F401 (used by the code you write)
import time


class SingleFlight:
    def __init__(self):
        """Given."""
        self.calls = {}  # key -> the asyncio.Task running the load
        self.started = 0  # how many loads were really started

    async def do(self, key, fn):
        """Return await fn(), but if a call for key is already running, wait for that one.

        Every caller gets the same result or the same exception. Once the call finishes,
        the key is forgotten, so the next caller starts a new load. Cancelling one caller
        must not cancel the shared call (other callers still wait for it).
        """
        # TODO: no task for key: create one with asyncio.get_running_loop().create_task(fn()),
        # TODO: store it, count it in self.started, and remove the key when it is done
        # TODO: (task.add_done_callback). Then await asyncio.shield(task).
        raise NotImplementedError("do")


def xfetch(now, expires, delta, beta, rng):
    """True if a reader at time `now` should refresh the entry early.

    delta: how long the last load took; beta: > 1 refreshes earlier, < 1 later. Refresh
    when now - delta * beta * ln(U) >= expires, U uniform in (0, 1]. -ln(U) is usually
    small, sometimes large, so the earliest readers rarely refresh and the ones just
    before expiry almost always do.
    """
    # TODO: 1 - rng.random() is in (0, 1], so its log never fails.
    raise NotImplementedError("xfetch")


class RefreshingCache:
    def __init__(self, loader, ttl, clock=time.monotonic, rng=None, beta=1.0):
        """Given. loader is `async def loader(key)`."""
        import random

        self.loader = loader
        self.ttl = ttl
        self.clock = clock
        self.rng = rng or random.Random()
        self.beta = beta
        self.entries = {}  # key -> (value, expires, delta)
        self.flight = SingleFlight()
        self.background = set()  # refresh tasks still running (keeps them alive)

    async def _load(self, key):
        """Given: run the loader, time it, store the entry."""
        t0 = self.clock()
        value = await self.loader(key)
        now = self.clock()
        self.entries[key] = (value, now + self.ttl, now - t0)
        return value

    async def get(self, key):
        """The value for key, loading it at most once at a time.

        - missing or expired: wait for a (single-flight) load;
        - fresh, but xfetch says refresh: start a single-flight load in the background
          and return the current value right away;
        - fresh: return it.
        """
        # TODO: the background refresh is a task wrapping self.flight.do(key, ...): keep it
        # TODO: in self.background until it finishes, or it may be garbage-collected.
        raise NotImplementedError("get")
