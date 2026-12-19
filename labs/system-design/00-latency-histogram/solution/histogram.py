"""Lab 0.1: a latency histogram with bounded memory and bounded relative error.

Values are non-negative integers (for example microseconds). Small values (below
2**sub_bits) get one bucket each, so they are exact. Above that, every power of two
[2**h, 2**(h+1)) is split into 2**sub_bits buckets of equal width 2**(h - sub_bits):
the width of a bucket is at most value / 2**sub_bits, so with sub_bits = 5 every
reported percentile is within 1/32 (about 3 %) of the true one. This is the idea
behind HdrHistogram, the histogram that wrk2, Gatling and many services use.
"""


def bucket_index(value, sub_bits):
    """Index of the bucket that holds value (value >= 0)."""
    sub = 1 << sub_bits
    if value < sub:
        return value
    shift = value.bit_length() - 1 - sub_bits
    return (shift + 1) * sub + (value >> shift) - sub


def bucket_range(index, sub_bits):
    """(lowest, highest) value that falls in bucket `index`, both inclusive."""
    sub = 1 << sub_bits
    if index < sub:
        return index, index
    shift = index // sub - 1
    low = (sub + index % sub) << shift
    return low, low + (1 << shift) - 1


class Histogram:
    def __init__(self, highest, sub_bits=5):
        """Given: track values 0..highest with 2**sub_bits buckets per power of two."""
        if highest < 1 or not 1 <= sub_bits <= 16:
            raise ValueError("need highest >= 1 and 1 <= sub_bits <= 16")
        self.highest = highest
        self.sub_bits = sub_bits
        self.counts = [0] * (bucket_index(highest, sub_bits) + 1)
        self.total = 0
        self.sum = 0
        self.min = None
        self.max = None

    def mean(self):
        """Given: the exact mean (the sum is kept exactly)."""
        if not self.total:
            raise ValueError("empty histogram")
        return self.sum / self.total

    def record(self, value, count=1):
        """Add `count` samples of `value`. ValueError if value is outside 0..highest."""
        if not 0 <= value <= self.highest or count < 1:
            raise ValueError(f"value {value} outside 0..{self.highest} (or count < 1)")
        self.counts[bucket_index(value, self.sub_bits)] += count
        self.total += count
        self.sum += value * count
        self.min = value if self.min is None else min(self.min, value)
        self.max = value if self.max is None else max(self.max, value)

    def percentile(self, p):
        """Nearest-rank percentile, 0 < p <= 100, reported as the top of its bucket.

        The sample of rank ceil(p/100 * total) lies in some bucket; return that bucket's
        highest value, but never more than the largest value recorded (so p100 is exact).
        """
        if not 0 < p <= 100:
            raise ValueError("p must be in (0, 100]")
        if not self.total:
            raise ValueError("empty histogram")
        # Integer arithmetic: ceil(p * total / 100) without float rounding surprises.
        rank = max(1, -(-round(p * 1000) * self.total // 100_000))
        seen = 0
        for i, c in enumerate(self.counts):
            seen += c
            if seen >= rank:
                return min(bucket_range(i, self.sub_bits)[1], self.max)
        raise AssertionError("unreachable: rank <= total")

    def merge(self, other):
        """Add every sample of `other` (same highest and sub_bits) into this histogram."""
        if (other.highest, other.sub_bits) != (self.highest, self.sub_bits):
            raise ValueError("histograms have different layouts")
        for i, c in enumerate(other.counts):
            self.counts[i] += c
        self.total += other.total
        self.sum += other.sum
        for v in (other.min, other.max):
            if v is not None:
                self.min = v if self.min is None else min(self.min, v)
                self.max = v if self.max is None else max(self.max, v)
