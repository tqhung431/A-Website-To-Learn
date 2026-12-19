"""Given: 8 servers, one 10x slower, at rising load. Which picker keeps the tail short?"""
import random

from balancers import HashRing, LeastOutstanding, PowerOfTwo, RoundRobin
from sim import percentile, poisson_arrivals, run

slowdown = [1.0] * 7 + [10.0]
n = 30_000
rng = random.Random(12)
work = [rng.expovariate(1 / 1000) for _ in range(n)]
print("p99 latency in ms (8 servers, server 7 is 10x slower)")
print(f"{'load':>6}{'round robin':>14}{'least':>10}{'p2c':>10}")
for load in (0.3, 0.6, 0.8, 0.9):
    arrivals = poisson_arrivals(n, mean_gap=1000 / (load * 7.1), seed=11)
    row = []
    for picker in (RoundRobin(8), LeastOutstanding(8), PowerOfTwo(8, random.Random(13))):
        lat, _ = run(picker, slowdown, arrivals, work)
        row.append(percentile(lat, 99) / 1000)
    print(f"{load:>6.0%}{row[0]:>14.1f}{row[1]:>10.1f}{row[2]:>10.1f}")

ring = HashRing([f"cache-{i}" for i in range(5)], vnodes=200)
keys = [f"user-{i}" for i in range(10_000)]
before = {k: ring.node_for(k) for k in keys}
ring.add("cache-5")
moved = sum(ring.node_for(k) != before[k] for k in keys)
mod_moved = sum(int(k[5:]) % 5 != int(k[5:]) % 6 for k in keys)
print(f"\nadding a 6th cache: hash ring moves {moved / len(keys):.0%} of keys, "
      f"hash % n moves {mod_moved / len(keys):.0%}")
