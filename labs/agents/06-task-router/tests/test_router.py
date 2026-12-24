import math
import unittest

from pricing import request_cost
from router import expected_cost, fanout_cost, route, single_agent_cost, wall_minutes
from table import TABLE


class TestRoute(unittest.TestCase):
    def test_expected_cost(self):
        c = expected_cost("claude-sonnet-5-6", 0.5, 100_000, 10_000, review_minutes=6, hourly_rate=50)
        self.assertAlmostEqual(c, (0.2 + 0.1 + 5.0) / 0.5)
        self.assertEqual(expected_cost("claude-sonnet-5-6", 0, 1, 1, review_minutes=1, hourly_rate=1), math.inf)

    def test_routes(self):
        got = {cat: route(TABLE, cat)[0] for cat in TABLE}
        self.assertEqual(got, {
            "find usages": ("claude-haiku-5-5", "low"),
            "rename across files": ("claude-sonnet-5-6", "medium"),
            "bug in unfamiliar code": ("claude-fable-5-2", "high"),
            "feature from a spec": ("claude-opus-5-6", "medium"),
            "design a migration plan": ("claude-fable-5-2", "high"),
        })

    def test_review_time_changes_the_answer(self):
        # with free review, the cheapest tokens that clear the bar win
        self.assertEqual(route(TABLE, "bug in unfamiliar code", hourly_rate=0)[0], ("claude-opus-5-6", "low"))

    def test_bar(self):
        self.assertEqual(route(TABLE, "design a migration plan", min_success=0.9), (None, math.inf))
        # Haiku clears a 60% bar, but its retries cost review time: Sonnet still wins unless review is free
        self.assertEqual(route(TABLE, "rename across files", min_success=0.6)[0], ("claude-sonnet-5-6", "medium"))
        self.assertEqual(route(TABLE, "rename across files", min_success=0.6, hourly_rate=0)[0],
                         ("claude-haiku-5-5", "medium"))


class TestFanout(unittest.TestCase):
    def test_tie_goes_to_the_first_setup(self):
        table = {"t": {"review": 0, "runs": {
            ("claude-sonnet-5-6", "low"): (0.9, 1_000, 100),
            ("claude-sonnet-5-6", "high"): (0.9, 1_000, 100),
        }}}
        self.assertEqual(route(table, "t")[0], ("claude-sonnet-5-6", "low"))

    def test_single(self):
        m = "claude-opus-5-6"
        want = (request_cost(m, 0, 10, cache_read=100, cache_write=50)
                + request_cost(m, 0, 10, cache_read=150, cache_write=60))
        self.assertAlmostEqual(single_agent_cost(m, 2, base=100, per_item=50, out_per_item=10), want)

    def test_fanout(self):
        w, lead = "claude-haiku-5-5", "claude-opus-5-6"
        want = (request_cost(w, 0, 10, cache_write=150) + 2 * request_cost(w, 0, 10, cache_read=100, cache_write=50)
                + request_cost(lead, 1_000 + 30, 200))
        got = fanout_cost(lead, w, 3, lead_base=1_000, worker_base=100, per_item=50, out_per_item=10, lead_out=200)
        self.assertAlmostEqual(got, want)

    def test_wall(self):
        self.assertEqual(wall_minutes(40, minutes_per_item=1.5), 60)
        self.assertEqual(wall_minutes(40, minutes_per_item=1.5, parallel=8, lead_minutes=3), 10.5)
        self.assertEqual(wall_minutes(41, minutes_per_item=1, parallel=8), 6)


if __name__ == "__main__":
    unittest.main()
