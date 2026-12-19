import unittest

from slo import SLO, MinuteCounter, burn_rate


class MinuteCounterTest(unittest.TestCase):
    def test_windows(self):
        c = MinuteCounter(capacity=100)
        for m in range(10):
            c.add(m, 100, m)  # minute m: 100 requests, m errors
        self.assertEqual(c.window(9, 1), (100, 9))
        self.assertEqual(c.window(9, 3), (300, 7 + 8 + 9))
        self.assertEqual(c.window(9, 50), (1000, 45), "before the first minute counts as 0")

    def test_several_adds_in_one_minute(self):
        c = MinuteCounter(capacity=10)
        c.add(5, 10, 1)
        c.add(5, 20, 2)
        self.assertEqual(c.window(5, 1), (30, 3))

    def test_gaps_are_empty_minutes(self):
        c = MinuteCounter(capacity=100)
        c.add(0, 100, 10)
        c.add(50, 100, 20)
        self.assertEqual(c.window(50, 1), (100, 20))
        self.assertEqual(c.window(49, 10), (0, 0))
        self.assertEqual(c.window(50, 51), (200, 30))

    def test_now_after_the_last_add(self):
        c = MinuteCounter(capacity=100)
        c.add(10, 100, 1)
        self.assertEqual(c.window(15, 5), (0, 0))
        self.assertEqual(c.window(15, 6), (100, 1))

    def test_ring_wraps_and_forgets(self):
        c = MinuteCounter(capacity=10)
        for m in range(25):
            c.add(m, 1, 0)
        self.assertEqual(c.window(24, 10), (10, 0))
        with self.assertRaises(ValueError):
            c.window(24, 20)

    def test_a_gap_longer_than_the_ring(self):
        c = MinuteCounter(capacity=10)
        c.add(0, 5, 5)
        c.add(1000, 7, 0)
        self.assertEqual(c.window(1000, 10), (7, 0))

    def test_time_only_moves_forward(self):
        c = MinuteCounter(capacity=10)
        c.add(5, 1)
        with self.assertRaises(ValueError):
            c.add(4, 1)


class BurnRateTest(unittest.TestCase):
    def test_burn_rate(self):
        self.assertAlmostEqual(burn_rate(1000, 1, 0.999), 1.0)
        self.assertAlmostEqual(burn_rate(1000, 50, 0.999), 50.0)
        self.assertEqual(burn_rate(0, 0, 0.999), 0.0)


class SLOTest(unittest.TestCase):
    def fill(self, slo, start, end, ratio, per_min=1000):
        for m in range(start, end):
            slo.add(m, per_min, round(per_min * ratio))

    def test_budget_remaining(self):
        slo = SLO(target=0.99, period_minutes=100)
        self.fill(slo, 0, 100, 0.0)
        self.assertEqual(slo.budget_remaining(99), 1.0)
        self.fill(slo, 100, 110, 0.05)  # 500 errors; allowed 1 % of 100 000 = 1000
        self.assertAlmostEqual(slo.budget_remaining(109), 0.5)
        self.assertEqual(SLO().budget_remaining(0), 1.0)

    def test_outage_pages_and_stops(self):
        slo = SLO()
        self.fill(slo, 0, 1000, 0.0)
        self.fill(slo, 1000, 1010, 1.0)
        self.assertIn(("page", 60, 5, 14.4), slo.firing(1009))
        self.fill(slo, 1010, 1100, 0.0)
        self.assertEqual([a for a in slo.firing(1099) if a[0] == "page"], [],
                         "the short windows let the pages stop")

    def test_short_window_alone_does_not_page(self):
        slo = SLO()
        self.fill(slo, 0, 1000, 0.0)
        self.fill(slo, 1000, 1002, 0.2)  # a 2-minute spike: the 5-minute burn is 80
        self.assertEqual(slo.firing(1001), [])

    def test_slow_leak_tickets_but_does_not_page(self):
        slo = SLO()
        self.fill(slo, 0, 4320, 0.0)
        self.fill(slo, 4320, 4320 + 900, 0.005)  # burn rate 5 for 15 hours
        self.assertEqual([a[0] for a in slo.firing(4320 + 899)], ["ticket"])


if __name__ == "__main__":
    unittest.main()
