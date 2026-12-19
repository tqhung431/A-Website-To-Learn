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
    # TODO: values below 2**sub_bits are their own index. Otherwise let
    # shift = value.bit_length() - 1 - sub_bits (how many low bits the bucket ignores);
    # the index is (shift + 1) * 2**sub_bits + (value >> shift) - 2**sub_bits.
    raise NotImplementedError("bucket_index")


def bucket_range(index, sub_bits):
    """(lowest, highest) value that falls in bucket `index`, both inclusive."""
    # TODO: the inverse of bucket_index. For index >= 2**sub_bits:
    # shift = index // 2**sub_bits - 1, lowest = (2**sub_bits + index % 2**sub_bits) << shift,
    # and the bucket is 2**shift values wide.
    raise NotImplementedError("bucket_range")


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
        # TODO: check the range (and count >= 1), bump the bucket, total, sum, min and max.
        raise NotImplementedError("record")

    def percentile(self, p):
        """Nearest-rank percentile, 0 < p <= 100, reported as the top of its bucket.

        The sample of rank ceil(p/100 * total) lies in some bucket; return that bucket's
        highest value, but never more than the largest value recorded (so p100 is exact).
        """
        # TODO: ValueError for a bad p or an empty histogram. Compute the rank without
        # float surprises, e.g. ceil(p * total / 100) as -(-round(p * 1000) * total // 100_000),
        # then walk the buckets adding counts until you reach it.
        raise NotImplementedError("percentile")

    def merge(self, other):
        """Add every sample of `other` (same highest and sub_bits) into this histogram."""
        # TODO: ValueError if the layouts differ; add the counts bucket by bucket, then
        # total, sum, min and max (either histogram may be empty).
        raise NotImplementedError("merge")
