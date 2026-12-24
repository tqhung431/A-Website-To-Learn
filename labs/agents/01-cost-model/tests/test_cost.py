import math
import unittest

from cost import attempt_cost, cheapest, cost_per_success, request_cost


class TestRequest(unittest.TestCase):
    def test_plain(self):
        self.assertAlmostEqual(request_cost("claude-opus-5-6", 1_000_000, 100_000), 4.0 + 2.0)
        self.assertAlmostEqual(request_cost("claude-sonnet-5-6", 20_000, 2_000), 0.06)
        self.assertAlmostEqual(request_cost("claude-haiku-5-5", 20_000, 2_000), 0.003)

    def test_cache(self):
        self.assertAlmostEqual(request_cost("claude-opus-5-6", 0, 0, cache_write=1_000_000), 5.0)
        self.assertAlmostEqual(request_cost("claude-opus-5-6", 0, 0, cache_write=1_000_000, ttl="1h"), 8.0)
        self.assertAlmostEqual(request_cost("claude-fable-5-2", 1_000, 0, cache_read=1_000_000), 0.2 + 0.008)

    def test_haiku_long_tier(self):
        self.assertAlmostEqual(request_cost("claude-haiku-5-5", 100_000, 0), 0.01)
        self.assertAlmostEqual(request_cost("claude-haiku-5-5", 100_001, 0), 100_001 * 0.5 / 1e6)
        # the tier looks at the whole prompt, cached part included
        self.assertAlmostEqual(request_cost("claude-haiku-5-5", 10_000, 1_000, cache_read=95_000),
                               (10_000 * 0.5 + 1_000 * 2.5 + 95_000 * 0.05) / 1e6)

    def test_batch(self):
        self.assertAlmostEqual(request_cost("claude-sonnet-5-6", 20_000, 2_000, batch=True), 0.03)

    def test_attempt(self):
        reqs = [{"input_tokens": 0, "cache_write": 10_000, "output_tokens": 500},
                {"input_tokens": 1_000, "cache_read": 10_000, "output_tokens": 500}]
        self.assertAlmostEqual(attempt_cost("claude-sonnet-5-6", reqs),
                               (10_000 * 2.5 + 500 * 10 + 1_000 * 2 + 10_000 * 0.1 + 500 * 10) / 1e6)


class TestPerSuccess(unittest.TestCase):
    def test_tokens_only(self):
        self.assertAlmostEqual(cost_per_success([(1.0, True), (1.0, False), (2.0, True)]), 2.0)
        self.assertEqual(cost_per_success([(1.0, False)]), math.inf)
        self.assertEqual(cost_per_success([]), math.inf)

    def test_review_time_counts_for_every_attempt(self):
        runs = [(0.1, False)] * 4 + [(0.1, True)]
        self.assertAlmostEqual(cost_per_success(runs, review_minutes=6, hourly_rate=50), 0.5 + 5 * 5.0)

    def test_cheapest(self):
        self.assertEqual(cheapest({"a": 3.0, "b": 1.0, "c": 1.0}), ("b", 1.0))
        self.assertEqual(cheapest({"a": math.inf}), (None, math.inf))


if __name__ == "__main__":
    unittest.main()
