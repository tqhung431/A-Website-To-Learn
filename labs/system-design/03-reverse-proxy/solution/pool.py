"""Lab 1.2: the backend pool behind the proxy: who is healthy, who gets the next request.

Two health mechanisms work together, as in Envoy, HAProxy or NGINX Plus:
- passive (outlier detection): `eject_after` failures IN A ROW take a backend out of
  rotation for `eject_for` seconds; when the time is up it gets traffic again;
- active (health checks): a probe that fails marks the backend down until a probe passes.
A draining backend gets no NEW requests; drain() returns once its last one finished.
"""
import asyncio
import contextlib
import random
import time


class Backend:
    """Given: one upstream server and what the pool knows about it."""

    def __init__(self, name, host, port):
        self.name = name
        self.host = host
        self.port = port
        self.outstanding = 0  # requests in flight right now
        self.failures = 0  # consecutive failures seen by the proxy
        self.ejected_until = 0.0  # passive ejection: no traffic before this clock time
        self.down = False  # active check failed
        self.draining = False
        self.idle = asyncio.Event()  # set while outstanding == 0
        self.idle.set()

    def __repr__(self):
        return f"Backend({self.name!r})"


class Pool:
    def __init__(self, backends, clock=time.monotonic, rng=None, eject_after=3, eject_for=10.0):
        """Given."""
        self.backends = list(backends)
        self.clock = clock
        self.rng = rng or random.Random()
        self.eject_after = eject_after
        self.eject_for = eject_for

    def by_name(self, name):
        return next(b for b in self.backends if b.name == name)

    @contextlib.contextmanager
    def track(self, b):
        """Given: count a request as in flight on b for the duration of the with-block."""
        b.outstanding += 1
        b.idle.clear()
        try:
            yield b
        finally:
            b.outstanding -= 1
            if b.outstanding == 0:
                b.idle.set()

    def available(self, b):
        """May b get a new request now? Not down, not draining, not (still) ejected."""
        return not b.down and not b.draining and self.clock() >= b.ejected_until

    def pick(self, exclude=()):
        """Power of two choices among the available backends not in `exclude`.

        Fewer in-flight requests wins; on a tie, the first of the two drawn. One
        candidate: that one. None: None.
        """
        candidates = [b for b in self.backends if self.available(b) and b not in exclude]
        if len(candidates) < 2:
            return candidates[0] if candidates else None
        a, b = self.rng.sample(candidates, 2)
        return b if b.outstanding < a.outstanding else a

    def report(self, b, ok):
        """Result of one request to b. A success clears the failure count; the
        eject_after-th failure in a row ejects b for eject_for seconds (and clears it)."""
        if ok:
            b.failures = 0
            return
        b.failures += 1
        if b.failures >= self.eject_after:
            b.failures = 0
            b.ejected_until = self.clock() + self.eject_for

    async def check_all(self, probe):
        """Run `await probe(b)` for every backend, at the same time.

        True: b is up, and a passive ejection is lifted (the check proves it works).
        False or an exception: b is down.
        """
        results = await asyncio.gather(*(probe(b) for b in self.backends), return_exceptions=True)
        for b, ok in zip(self.backends, results):
            if ok is True:
                b.down = False
                b.ejected_until = 0.0
                b.failures = 0
            else:
                b.down = True

    async def drain(self, b):
        """Stop sending new requests to b, then wait until its in-flight ones finish."""
        b.draining = True
        await b.idle.wait()
