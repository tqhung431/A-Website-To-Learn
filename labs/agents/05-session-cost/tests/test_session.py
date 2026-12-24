import unittest

from pricing import request_cost
from session import simulate

M = "claude-sonnet-5-6"


def turn(t, task="a", new=1_000, out=100):
    return {"t": t, "task": task, "new": new, "out": out}


class TestSession(unittest.TestCase):
    def test_first_request_writes_everything(self):
        r = simulate([turn(0)], M, base=10_000)
        self.assertAlmostEqual(r["cost"], request_cost(M, 0, 100, cache_write=11_000))
        self.assertEqual((r["requests"], r["hit_rate"]), (1, 0.0))

    def test_warm_cache_reads_the_previous_prompt(self):
        r = simulate([turn(0), turn(60)], M, base=10_000)
        second = request_cost(M, 0, 100, cache_read=11_000, cache_write=1_100)
        self.assertAlmostEqual(r["cost"], request_cost(M, 0, 100, cache_write=11_000) + second)
        self.assertAlmostEqual(r["hit_rate"], 11_000 / (11_000 + 12_100))

    def test_cache_expires(self):
        r = simulate([turn(0), turn(301)], M, base=10_000)
        self.assertEqual(r["hit_rate"], 0.0)
        self.assertGreater(simulate([turn(0), turn(301)], M, base=10_000, ttl="1h")["hit_rate"], 0)
        self.assertGreater(simulate([turn(0), turn(300)], M, base=10_000)["hit_rate"], 0)

    def test_one_hour_cache_writes_cost_double(self):
        r = simulate([turn(0), turn(3000)], M, base=10_000, ttl="1h")
        want = (request_cost(M, 0, 100, cache_write=11_000, ttl="1h")
                + request_cost(M, 0, 100, cache_read=11_000, cache_write=1_100, ttl="1h"))
        self.assertAlmostEqual(r["cost"], want)

    def test_clear_keeps_only_the_base_prefix(self):
        turns = [turn(0, "a"), turn(60, "a"), turn(120, "b")]
        r = simulate(turns, M, base=10_000, clear_between_tasks=True)
        third = request_cost(M, 0, 100, cache_read=10_000, cache_write=1_000)
        first_two = simulate(turns[:2], M, base=10_000)["cost"]
        self.assertAlmostEqual(r["cost"], first_two + third)
        self.assertAlmostEqual(r["by_task"]["b"], third)
        self.assertEqual(list(r["by_task"]), ["a", "b"])

    def test_without_clear_history_grows(self):
        turns = [turn(60 * i, "a" if i < 5 else "b") for i in range(10)]
        keep = simulate(turns, M, base=10_000)
        clear = simulate(turns, M, base=10_000, clear_between_tasks=True)
        self.assertLess(clear["by_task"]["b"], keep["by_task"]["b"])
        self.assertAlmostEqual(clear["by_task"]["a"], keep["by_task"]["a"])

    def test_compaction(self):
        turns = [turn(60 * i, new=5_000, out=1_000) for i in range(4)]
        r = simulate(turns, M, base=10_000, compact_at=25_000, summary_tokens=2_000)
        # before turn 3 the history is 18 000: base + history = 28 000 > 25 000; the previous prompt was 27 000
        self.assertEqual((r["requests"], r["compactions"]), (5, 1))
        compact = request_cost(M, 0, 2_000, cache_read=27_000, cache_write=1_000)
        after = request_cost(M, 0, 1_000, cache_read=10_000, cache_write=7_000)
        before = simulate(turns[:3], M, base=10_000)["cost"]
        self.assertAlmostEqual(r["cost"], before + compact + after)


if __name__ == "__main__":
    unittest.main()
