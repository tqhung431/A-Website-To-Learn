"""Given: hit ratio vs. cache size on skewed traffic, and what TTL jitter does to a refill."""
import random

from cache import LRUCache, jittered_ttl
from workload import zipf_keys

keys = zipf_keys(10_000, 1.0, 200_000, seed=1)
print("10 000 keys, 200 000 requests, Zipf s = 1.0")
print(f"{'cache size':>12}{'hit ratio':>11}")
for size in (100, 500, 1000, 2500, 5000):
    c = LRUCache(size)
    for k in keys:
        c.get_or_load(k, lambda k: k)
    print(f"{size:>12}{c.hit_ratio():>11.1%}")


class Clock:
    now = 0.0


def misses_per_second(spread):
    """1000 hot keys all loaded at t = 0, ttl 60 s, each read 10 times a second."""
    clock = Clock()
    c = LRUCache(2000, clock=lambda: clock.now)
    rng = random.Random(2)
    worst = 0
    for second in range(130):
        clock.now = second
        before = c.stats["misses"]
        for k in range(1000):
            for _ in range(10):
                c.get_or_load(k, lambda k: k, ttl=jittered_ttl(60, spread, rng))
        worst = max(worst, c.stats["misses"] - before if second else 0)
    return worst


print("\n1000 keys cached together, ttl 60 s: worst second of database loads after t = 0")
for spread in (0.0, 0.1, 0.3):
    print(f"  jitter ±{spread:.0%}: {misses_per_second(spread):5} loads in one second")
