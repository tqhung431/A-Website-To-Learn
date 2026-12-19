"""Given: small versions of what earlier labs built, so this lab stands on its own.

  LRU          an LRU cache (Lab 2.1, without TTL: a link never changes)
  TokenBucket  a rate limiter (Lab 4.1)
  Limiters     one TokenBucket per client, at most max_keys of them (Lab 4.1's KeyedLimiter)
  Metrics      counters and a latency summary (Lab 0.1 did this properly with a histogram)
"""
import collections
import time


class LRU:
    def __init__(self, capacity):
        self.capacity = capacity
        self.data = collections.OrderedDict()

    def get(self, key, default=None):
        if key not in self.data:
            return default
        self.data.move_to_end(key)
        return self.data[key]

    def put(self, key, value):
        self.data[key] = value
        self.data.move_to_end(key)
        if len(self.data) > self.capacity:
            self.data.popitem(last=False)


class TokenBucket:
    def __init__(self, rate, burst, clock=time.monotonic):
        self.rate, self.burst, self.clock = rate, burst, clock
        self.tokens, self.last = float(burst), clock()

    def try_acquire(self):
        now = self.clock()
        self.tokens = min(self.burst, self.tokens + (now - self.last) * self.rate)
        self.last = now
        if self.tokens >= 1 - 1e-9:
            self.tokens -= 1
            return True
        return False

    def retry_after(self):
        return max(0.0, (1 - self.tokens) / self.rate)


class Limiters:
    def __init__(self, rate, burst, max_keys=10_000, clock=time.monotonic):
        self.make = lambda: TokenBucket(rate, burst, clock)
        self.buckets = LRU(max_keys)

    def bucket(self, key):
        b = self.buckets.get(key)
        if b is None:
            b = self.make()
            self.buckets.put(key, b)
        return b


class Metrics:
    def __init__(self, keep=10_000):
        self.counters = collections.Counter()
        self.latencies = collections.deque(maxlen=keep)  # seconds, the most recent `keep`

    def inc(self, name, n=1):
        self.counters[name] += n

    def observe(self, seconds):
        self.latencies.append(seconds)

    def percentile(self, q):
        if not self.latencies:
            return 0.0
        s = sorted(self.latencies)
        return s[min(len(s) - 1, int(q * len(s)))]

    def render(self):
        """The text a GET /metrics returns: one 'name value' per line."""
        lines = [f"{k} {v}" for k, v in sorted(self.counters.items())]
        lines += [f"latency_p50_ms {1000 * self.percentile(0.5):.2f}",
                  f"latency_p99_ms {1000 * self.percentile(0.99):.2f}"]
        return "\n".join(lines) + "\n"
