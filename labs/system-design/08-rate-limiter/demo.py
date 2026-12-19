"""Given: three limiters at 100 requests/s, then one shared limit against per-client limits."""
import random

from limiter import FixedWindow, KeyedLimiter, SlidingWindowCounter, TokenBucket


class Clock:
    now = 0.0

    def __call__(self):
        return self.now


def boundary():
    print("100 requests at t=0.99 s, then 100 at t=1.00 s, limit 100/s:")
    for name, make in [
        ("fixed window          ", lambda c: FixedWindow(100, clock=c)),
        ("sliding window counter", lambda c: SlidingWindowCounter(100, clock=c)),
        ("token bucket, burst 100", lambda c: TokenBucket(100, 100, clock=c)),
    ]:
        c = Clock()
        lim = make(c)
        call = lim.allow if hasattr(lim, "allow") else lim.try_acquire
        got = []
        for t in (0.99, 1.00):
            c.now = t
            got.append(sum(call() for _ in range(100)))
        print(f"  {name:24s} {got[0]:4d} + {got[1]:4d} = {sum(got):4d} in 10 ms")


def neighbours(seconds=10):
    """One client sends 5000/s, twenty send 10/s each. Server capacity: 1000/s."""
    print("\none client at 5000 req/s, twenty at 10 req/s, server capacity 1000 req/s:")
    c = Clock()
    shared = TokenBucket(1000, 100, clock=c)
    keyed = KeyedLimiter(lambda: TokenBucket(100, 20, clock=c))
    for name, allow in [("one shared limit       ", lambda key: shared.try_acquire()),
                        ("100 req/s per client   ", keyed.allow)]:
        ok = {"heavy": 0, "light": 0}
        sent = {"heavy": 0, "light": 0}
        rng = random.Random(1)
        for tick in range(seconds * 1000):  # 1 ms steps; light client i sends at i*5 ms
            c.now = tick / 1000
            batch = ["heavy"] * 5
            if tick % 5 == 0:
                batch.append(f"light-{tick % 100 // 5}")
            rng.shuffle(batch)  # who gets there first within the millisecond
            for key in batch:
                kind = "heavy" if key == "heavy" else "light"
                sent[kind] += 1
                ok[kind] += allow(key)
        print(f"  {name} heavy client {100 * ok['heavy'] / sent['heavy']:5.1f}% served,"
              f" light clients {100 * ok['light'] / sent['light']:5.1f}% served")


boundary()
neighbours()
