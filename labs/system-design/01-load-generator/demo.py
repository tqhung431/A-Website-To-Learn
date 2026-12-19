"""Given: the same server, measured two ways, and what load does to latency."""
import random

from loadgen import closed_loop, mean_in_flight, open_loop
from stats import latencies, percentile

MS = 1000
service = [10 * MS] * 2000
service[1000] = 2000 * MS  # one 2-second stall

print("one 2 s stall in 2000 requests of 10 ms")
print(f"{'':16}{'p50':>9}{'p99':>9}{'p99.9':>9}{'max':>9}  (ms)")
for name, pairs in (("closed loop", closed_loop(service)),
                    ("open, 20 ms", open_loop(service, interval=20 * MS))):
    lat = latencies(pairs)
    row = "".join(f"{percentile(lat, p) / MS:9.0f}" for p in (50, 99, 99.9, 100))
    print(f"{name:16}{row}")

print("\nload vs latency: 1 worker, random work averaging 8 ms")
print(f"{'utilisation':>12}{'mean':>9}{'p99':>9}{'in flight':>11}")
rng = random.Random(1)
work = [int(rng.expovariate(1 / (8 * MS))) for _ in range(20_000)]
for util in (0.5, 0.7, 0.8, 0.9, 0.95):
    pairs = open_loop(work, interval=int(8 * MS / util))
    lat = latencies(pairs)
    print(f"{util:>11.0%} {sum(lat) / len(lat) / MS:8.1f} {percentile(lat, 99) / MS:8.1f}"
          f" {mean_in_flight(pairs):10.2f}")
