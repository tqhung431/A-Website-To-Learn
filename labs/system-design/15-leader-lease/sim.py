"""Given: two workers, A and B, competing for a lease and writing to one resource.

  run(check_expiry=True, fencing=True, pause=None, partition=None, a_clock=1.0,
      max_drift=0.0, seconds=60) -> dict

Time moves in 0.1 s steps. A starts first and gets the lease. The leader renews every
ttl / 3 and writes every 0.5 s; a write is decided (after checking the lease, if
check_expiry) in one step and sent in the next, so a pause can fall between the two.
  pause:      (start, end) real seconds during which A is frozen (a GC pause)
  partition:  (start, end) during which A cannot reach the lease store (but can still
              reach the resource)
  a_clock:    how fast A's clock runs (0.75 = 25 % slow)
A write is *stale* if a newer token has been handed out by the time the resource gets it.
"""
from lease import FencedResource, LeaseStore, LocalLease

TTL = 10.0


class Clock:
    def __init__(self):
        self.now = 0.0

    def __call__(self):
        return self.now


class Worker:
    def __init__(self, name, store, resource, check_expiry, max_drift, rate=1.0, start=0.0):
        self.name, self.store, self.resource = name, store, resource
        self.check_expiry, self.max_drift, self.rate = check_expiry, max_drift, rate
        self.token = self.lease = self.pending = None
        self.next_try, self.next_renew, self.next_write = start, 0.0, 0.0
        self.pause = self.partition = None
        self.writes = self.stale = 0

    @staticmethod
    def inside(span, now):
        return span is not None and span[0] <= now < span[1]

    def step(self, now):
        if self.inside(self.pause, now):
            return
        local = now * self.rate
        cut_off = self.inside(self.partition, now)
        if self.pending is not None:
            token, value = self.pending
            self.pending = None
            if self.resource.write("data", value, token):
                self.writes += 1
                self.stale += token < self.store.last_token["leader"]
        if self.token is None:
            if now >= self.next_try and not cut_off:
                self.next_try = now + 1.0
                token = self.store.acquire("leader", self.name, TTL)
                if token is not None:
                    self.token = token
                    self.lease = LocalLease(local, TTL, self.max_drift)
                    self.next_renew = now + TTL / 3
            return
        if now >= self.next_renew:
            self.next_renew = now + TTL / 3
            if not cut_off:
                if self.store.renew("leader", self.name, self.token, TTL):
                    self.lease = LocalLease(local, TTL, self.max_drift)
                else:
                    self.token = None
                    return
        if self.check_expiry and not self.lease.valid(local):
            self.token = None
            return
        if now >= self.next_write:
            self.next_write = now + 0.5
            self.pending = (self.token, f"{self.name}@{now:.1f}")


def run(check_expiry=True, fencing=True, pause=None, partition=None, a_clock=1.0,
        max_drift=0.0, seconds=60):
    clock = Clock()
    store = LeaseStore(clock)
    resource = FencedResource(fencing)
    a = Worker("A", store, resource, check_expiry, max_drift, rate=a_clock)
    b = Worker("B", store, resource, check_expiry, max_drift, start=0.05)
    a.pause, a.partition = pause, partition
    for step in range(int(seconds * 10)):
        clock.now = step / 10
        a.step(clock.now)
        b.step(clock.now)
    return {"A": a.writes, "B": b.writes, "stale": a.stale + b.stale,
            "rejected": resource.rejected, "tokens": store.last_token["leader"]}
