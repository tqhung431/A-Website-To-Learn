import random
import unittest

from loadgen import closed_loop, mean_in_flight, open_loop, simulate
from stats import latencies, percentile

MS = 1000  # microseconds


def stall_workload(n=2000, at=1000):
    """10 ms per request, except one request that takes 2 s (a GC pause, a locked table)."""
    service = [10 * MS] * n
    service[at] = 2000 * MS
    return service


class TestSimulate(unittest.TestCase):
    def test_one_worker_queues_in_order(self):
        self.assertEqual(simulate([0, 0, 0], [5, 5, 5]), [5, 10, 15])
        self.assertEqual(simulate([0, 100, 101], [10, 10, 10]), [10, 110, 120])
        self.assertEqual(simulate([], []), [])

    def test_several_workers(self):
        # Two workers: requests 0 and 1 run together; 2 waits for the first free worker.
        self.assertEqual(simulate([0, 0, 0, 0], [10, 3, 4, 1], workers=2), [10, 3, 7, 8])

    def test_bad_arguments(self):
        with self.assertRaises(ValueError):
            simulate([0], [1], workers=0)
        with self.assertRaises(ValueError):
            simulate([0, 1], [1])


class TestGenerators(unittest.TestCase):
    def test_closed_loop_waits_for_each_response(self):
        pairs = closed_loop([5, 7, 3])
        self.assertEqual(pairs, [(0, 5), (5, 12), (12, 15)])
        self.assertEqual(closed_loop([5, 7], think=10), [(0, 5), (15, 22)])

    def test_closed_loop_with_clients_and_workers(self):
        pairs = closed_loop([10, 10, 10, 10], clients=2, workers=1)
        self.assertEqual(pairs, [(0, 10), (0, 20), (10, 30), (20, 40)])
        pairs = closed_loop([10, 10, 10, 10], clients=2, workers=2)
        self.assertEqual(pairs, [(0, 10), (0, 10), (10, 20), (10, 20)])
        # the client whose answer came back first sends next, not the next client in turn
        pairs = closed_loop([10, 1, 1, 1], clients=2, workers=2)
        self.assertEqual(pairs, [(0, 10), (0, 1), (1, 2), (2, 3)])
        with self.assertRaises(ValueError):
            closed_loop([1], clients=0)

    def test_open_loop_keeps_the_schedule(self):
        self.assertEqual(open_loop([5, 5, 5], interval=10), [(0, 5), (10, 15), (20, 25)])
        # A slow request does not delay the next one's intended start...
        self.assertEqual(open_loop([25, 5, 5], interval=10), [(0, 25), (10, 30), (20, 35)])
        with self.assertRaises(ValueError):
            open_loop([1], interval=0)

    def test_coordinated_omission(self):
        service = stall_workload()
        closed = latencies(closed_loop(service))
        # The naive benchmark sees one slow request out of 2000: p99 and even p99.9 look perfect.
        self.assertEqual(percentile(closed, 99), 10 * MS)
        self.assertEqual(percentile(closed, 99.9), 10 * MS)
        # Users arriving every 20 ms (50 % load) do not stop arriving during the stall:
        # about 100 of them wait behind it, and more while the backlog drains.
        opened = latencies(open_loop(service, interval=20 * MS))
        self.assertGreater(percentile(opened, 99), 1000 * MS)
        self.assertGreater(sum(1 for x in opened if x > 100 * MS), 150)
        self.assertEqual(percentile(opened, 50), 10 * MS)
        self.assertEqual(max(opened), max(closed))  # the stall itself is seen by both


class TestLittlesLaw(unittest.TestCase):
    def test_simple_cases(self):
        self.assertEqual(mean_in_flight([(0, 10)]), 1.0)
        self.assertEqual(mean_in_flight([(0, 10), (0, 10)]), 2.0)
        self.assertEqual(mean_in_flight([(0, 10), (5, 20)]), 1.25)  # 25 request-us over 20 us
        with self.assertRaises(ValueError):
            mean_in_flight([])

    def test_l_equals_lambda_times_w(self):
        rng = random.Random(3)
        service = [int(rng.expovariate(1 / (8 * MS))) for _ in range(5000)]
        pairs = open_loop(service, interval=10 * MS, workers=1)  # 80 % utilisation
        span = max(e for _, e in pairs) - min(s for s, _ in pairs)
        throughput = len(pairs) / span
        w = sum(latencies(pairs)) / len(pairs)
        self.assertAlmostEqual(mean_in_flight(pairs), throughput * w, places=6)
        # Queueing: at 80 % load the mean latency is more than twice the 8 ms of work.
        self.assertGreater(w, 2 * 8 * MS)


if __name__ == "__main__":
    unittest.main()
