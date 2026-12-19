"""Given: a cluster of single-worker FIFO servers in front of a picker.

Each server i is `slowdown[i]` times slower than a normal one. When a request arrives
the picker sees how many requests each server still holds (queued or running), the way
a real load balancer counts its own in-flight requests, and returns a server index.
Time is in microseconds.
"""
import heapq
import random


def poisson_arrivals(n, mean_gap, seed):
    """n arrival times with exponential gaps (independent users), sorted."""
    rng = random.Random(seed)
    t = 0.0
    out = []
    for _ in range(n):
        t += rng.expovariate(1 / mean_gap)
        out.append(t)
    return out


def run(picker, slowdown, arrivals, work):
    """Send request i (arriving at arrivals[i], needing work[i]) to picker.pick(outstanding).

    Returns (latencies, requests per server).
    """
    n = len(slowdown)
    free_at = [0.0] * n
    pending = [[] for _ in range(n)]  # completion times still in the future, per server
    outstanding = [0] * n
    sent = [0] * n
    latencies = []
    for at, w in zip(arrivals, work):
        for s in range(n):
            while pending[s] and pending[s][0] <= at:
                heapq.heappop(pending[s])
                outstanding[s] -= 1
        s = picker.pick(list(outstanding))
        start = max(at, free_at[s])
        free_at[s] = start + w * slowdown[s]
        heapq.heappush(pending[s], free_at[s])
        outstanding[s] += 1
        sent[s] += 1
        latencies.append(free_at[s] - at)
    return latencies, sent


def percentile(values, p):
    s = sorted(values)
    return s[max(1, -(-round(p * 1000) * len(s) // 100_000)) - 1]
