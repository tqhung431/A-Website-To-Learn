"""Given: why the mean lies. Simulated request latencies of one service, in microseconds."""
import random

from histogram import Histogram

rng = random.Random(42)
h = Histogram(60_000_000)
for _ in range(100_000):
    if rng.random() < 0.003:  # 0.3 % of requests hit a 400-900 ms stall (GC, lock, disk)
        h.record(rng.randint(400_000, 900_000))
    else:
        h.record(int(rng.lognormvariate(9.2, 0.35)))  # mostly around 10 ms

print(f"{'requests':>10} {h.total}")
print(f"{'mean':>10} {h.mean() / 1000:8.1f} ms")
for p in (50, 90, 99, 99.9, 99.99, 100):
    print(f"{'p' + str(p):>10} {h.percentile(p) / 1000:8.1f} ms")
print(f"{'buckets':>10} {len(h.counts)} counters for 0..60 s")
