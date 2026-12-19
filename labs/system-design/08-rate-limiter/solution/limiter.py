"""Lab 4.1: rate limiters.

Three ways to say "at most N requests per second":

  FixedWindow           (given) count per calendar window; lets 2N through around a boundary
  SlidingWindowCounter  the current and previous windows, weighted: smooth, two integers
  TokenBucket           a bucket of `burst` tokens refilled at `rate`/s: allows short bursts

KeyedLimiter keeps one limiter per client key (API key, user, IP) in bounded memory.
All of them take a `clock` so the tests and the demo can run on simulated time.
"""
import collections
import math
import time

EPS = 1e-9  # 0.1 * 10 is 0.9999999999999999 in floating point


class FixedWindow:
    """Given: at most `limit` requests per window, the window being [k*window, (k+1)*window)."""

    def __init__(self, limit, window=1.0, clock=time.monotonic):
        self.limit = limit
        self.window = window
        self.clock = clock
        self.current = None
        self.count = 0

    def allow(self):
        k = math.floor(self.clock() / self.window)
        if k != self.current:
            self.current, self.count = k, 0
        if self.count < self.limit:
            self.count += 1
            return True
        return False


class SlidingWindowCounter:
    """Estimate the count over the last `window` seconds from two fixed windows:

        estimate = previous * (1 - elapsed / window) + current

    where `elapsed` is how far we are into the current window. It assumes the previous
    window's requests were spread evenly. Memory: two counters, whatever the limit.
    """

    def __init__(self, limit, window=1.0, clock=time.monotonic):
        """Given."""
        self.limit = limit
        self.window = window
        self.clock = clock
        self.current = 0  # index of the current window
        self.current_count = 0
        self.previous_count = 0

    def _roll(self, k):
        """Move to window k. The previous count is the old current one if k is the next
        window, else 0 (a window or more had no requests)."""
        if k == self.current:
            return
        self.previous_count = self.current_count if k == self.current + 1 else 0
        self.current = k
        self.current_count = 0

    def estimate(self):
        """The weighted count over the last window, as of now."""
        now = self.clock()
        k = math.floor(now / self.window)
        self._roll(k)
        elapsed = now - k * self.window
        return self.previous_count * (1 - elapsed / self.window) + self.current_count

    def allow(self):
        """Count the request and return True if the estimate stays within the limit."""
        if self.estimate() + 1 <= self.limit + EPS:
            self.current_count += 1
            return True
        return False


class TokenBucket:
    """`burst` tokens at most, `rate` tokens added per second; a request takes `cost` tokens.

    Long-run rate is `rate`; after a quiet spell, up to `burst` requests can go at once.
    No timer: the refill is computed from the time elapsed whenever the bucket is used.
    """

    def __init__(self, rate, burst, clock=time.monotonic):
        """Given: the bucket starts full."""
        self.rate = rate
        self.burst = burst
        self.clock = clock
        self.tokens = float(burst)
        self.last = clock()

    def _refill(self):
        """Add rate * elapsed tokens, capped at burst; move `last` to now."""
        now = self.clock()
        self.tokens = min(self.burst, self.tokens + (now - self.last) * self.rate)
        self.last = now

    def try_acquire(self, cost=1):
        """Take `cost` tokens and return True, or take nothing and return False."""
        if cost > self.burst:
            return False
        self._refill()
        if self.tokens >= cost - EPS:
            self.tokens -= cost
            return True
        return False

    def retry_after(self, cost=1):
        """Seconds until `cost` tokens will be there (0 if they already are): the value
        of an HTTP 429 Retry-After header. math.inf if cost > burst."""
        if cost > self.burst:
            return math.inf
        self._refill()
        return max(0.0, (cost - self.tokens) / self.rate)


class KeyedLimiter:
    """One limiter per key, made by `factory()`, at most `max_keys` of them in memory.

    When full, the least recently used key is dropped: its client starts again with a fresh
    (full) limiter. That is a deliberate trade: memory is bounded and an idle client loses
    nothing it would not have got back by waiting anyway.
    """

    def __init__(self, factory, max_keys=10_000):
        """Given."""
        self.factory = factory
        self.max_keys = max_keys
        self.limiters = collections.OrderedDict()
        self.dropped = 0

    def allow(self, key):
        """allow()/try_acquire() on this key's limiter, creating it if needed."""
        lim = self.limiters.get(key)
        if lim is None:
            lim = self.limiters[key] = self.factory()
            if len(self.limiters) > self.max_keys:
                self.limiters.popitem(last=False)
                self.dropped += 1
        else:
            self.limiters.move_to_end(key)
        return lim.allow() if hasattr(lim, "allow") else lim.try_acquire()
