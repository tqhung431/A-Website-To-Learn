import random
import unittest

from histogram import Histogram, bucket_index, bucket_range


def exact_percentile(values, p):
    """Nearest-rank percentile of a list (what the histogram approximates)."""
    s = sorted(values)
    rank = max(1, -(-round(p * 1000) * len(s) // 100_000))
    return s[rank - 1]


class TestBuckets(unittest.TestCase):
    def test_small_values_are_exact(self):
        for v in range(32):
            self.assertEqual(bucket_index(v, 5), v)
            self.assertEqual(bucket_range(v, 5), (v, v))

    def test_examples(self):
        self.assertEqual(bucket_index(32, 5), 32)
        self.assertEqual(bucket_index(63, 5), 63)
        self.assertEqual(bucket_index(64, 5), 64)  # from here buckets are 2 wide
        self.assertEqual(bucket_index(65, 5), 64)
        self.assertEqual(bucket_range(64, 5), (64, 65))
        self.assertEqual(bucket_index(1000, 5), 190)
        self.assertEqual(bucket_range(190, 5), (992, 1007))

    def test_buckets_tile_the_number_line(self):
        for sub_bits in (1, 3, 5):
            for v in range(0, 20_000, 7):
                low, high = bucket_range(bucket_index(v, sub_bits), sub_bits)
                self.assertLessEqual(low, v)
                self.assertLessEqual(v, high)
            for i in range(bucket_index(20_000, sub_bits)):
                self.assertEqual(bucket_range(i, sub_bits)[1] + 1, bucket_range(i + 1, sub_bits)[0])

    def test_bucket_width_is_bounded_by_the_value(self):
        for v in (100, 4097, 123_456, 10**9 + 7):
            low, high = bucket_range(bucket_index(v, 5), 5)
            self.assertLessEqual(high - low + 1, max(1, v / 32))

    def test_memory_does_not_grow_with_the_range(self):
        hour_us = 3_600_000_000
        h = Histogram(hour_us)
        self.assertLess(len(h.counts), 1000)  # one hour in microseconds, under 1000 counters
        for v in (0, 1, hour_us):
            h.record(v)
        self.assertEqual(h.total, 3)


class TestHistogram(unittest.TestCase):
    def test_record_checks_range(self):
        h = Histogram(1000)
        for bad in (-1, 1001):
            with self.assertRaises(ValueError):
                h.record(bad)
        with self.assertRaises(ValueError):
            h.record(5, count=0)
        self.assertEqual(h.total, 0)

    def test_empty_and_bad_p(self):
        h = Histogram(1000)
        with self.assertRaises(ValueError):
            h.percentile(50)
        h.record(10)
        for bad in (0, -5, 100.5):
            with self.assertRaises(ValueError):
                h.percentile(bad)

    def test_exact_for_small_values(self):
        h = Histogram(1000)
        for v in range(1, 31):
            h.record(v)
        self.assertEqual(h.percentile(50), 15)
        self.assertEqual(h.percentile(90), 27)
        self.assertEqual(h.percentile(100), 30)
        self.assertEqual((h.min, h.max, h.total), (1, 30, 30))
        self.assertAlmostEqual(h.mean(), 15.5)

    def test_count_records_many_samples(self):
        h = Histogram(10_000)
        h.record(5, count=99)
        h.record(9000)
        self.assertEqual(h.total, 100)
        self.assertEqual(h.percentile(99), 5)
        self.assertEqual(h.percentile(99.5), 9000)  # rank 100: the slow one
        self.assertEqual(h.max, 9000)

    def test_rank_uses_exact_arithmetic(self):
        h = Histogram(1000, sub_bits=10)  # every value 0..1023 has its own bucket
        for v in range(1, 1001):
            h.record(v)
        # rank 999; in floats 99.9 / 100 * 1000 is 999.0000000000001, and ceil gives 1000
        self.assertEqual(h.percentile(99.9), 999)

    def test_relative_error_on_skewed_latencies(self):
        rng = random.Random(7)
        values = [int(rng.lognormvariate(8, 1.2)) for _ in range(20_000)]
        values += [rng.randint(2_000_000, 3_000_000) for _ in range(30)]  # rare stalls
        h = Histogram(10_000_000)
        for v in values:
            h.record(v)
        for p in (50, 90, 99, 99.9, 99.99, 100):
            exact = exact_percentile(values, p)
            got = h.percentile(p)
            self.assertGreaterEqual(got, exact, f"p{p}")
            self.assertLessEqual(got, exact * (1 + 1 / 32), f"p{p}")
        self.assertEqual(h.percentile(100), max(values))
        self.assertAlmostEqual(h.mean(), sum(values) / len(values))

    def test_merge_equals_recording_everything(self):
        rng = random.Random(1)
        parts = [[rng.randint(0, 50_000) for _ in range(n)] for n in (500, 3000, 0, 40)]
        merged = Histogram(100_000)
        for part in parts:
            h = Histogram(100_000)
            for v in part:
                h.record(v)
            merged.merge(h)
        everything = [v for part in parts for v in part]
        whole = Histogram(100_000)
        for v in everything:
            whole.record(v)
        self.assertEqual(merged.counts, whole.counts)
        self.assertEqual((merged.total, merged.sum, merged.min, merged.max),
                         (whole.total, whole.sum, whole.min, whole.max))
        for p in (50, 99, 99.9):
            self.assertEqual(merged.percentile(p), whole.percentile(p))

    def test_merge_into_empty_and_layout_check(self):
        a, b = Histogram(1000), Histogram(1000)
        b.record(700)
        a.merge(b)
        self.assertEqual((a.min, a.max, a.total), (700, 700, 1))
        with self.assertRaises(ValueError):
            a.merge(Histogram(1000, sub_bits=4))
        with self.assertRaises(ValueError):
            a.merge(Histogram(2000))


if __name__ == "__main__":
    unittest.main()
