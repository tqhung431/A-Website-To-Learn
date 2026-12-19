"""Given: exact nearest-rank percentiles of a small list (Lab 0.1 does it in bounded memory)."""


def percentile(values, p):
    """Nearest-rank percentile, 0 < p <= 100."""
    if not values or not 0 < p <= 100:
        raise ValueError("need values and 0 < p <= 100")
    s = sorted(values)
    rank = max(1, -(-round(p * 1000) * len(s) // 100_000))
    return s[rank - 1]


def latencies(pairs):
    """Latency of each (start, end) pair."""
    return [end - start for start, end in pairs]
