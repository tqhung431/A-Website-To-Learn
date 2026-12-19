import unittest

from jobqueue import JobQueue
from sim import simulate


class FakeClock:
    def __init__(self):
        self.now = 0.0

    def __call__(self):
        return self.now


class JobQueueTest(unittest.TestCase):
    def setUp(self):
        self.c = FakeClock()
        self.q = JobQueue(visibility_timeout=30, max_receives=3, clock=self.c)

    def test_fifo_by_visibility_time(self):
        for body in "abc":
            self.q.send(body)
            self.c.now += 1
        got = self.q.receive(10)
        self.assertEqual([m.body for m in got], ["a", "b", "c"])
        self.assertEqual([m.receive_count for m in got], [1, 1, 1])

    def test_delayed_message(self):
        self.q.send("later", delay=10)
        self.assertEqual(self.q.receive(), [])
        self.c.now = 10
        self.assertEqual([m.body for m in self.q.receive()], ["later"])

    def test_received_message_is_hidden_until_timeout(self):
        self.q.send("x")
        m = self.q.receive()[0]
        self.c.now = 29.9
        self.assertEqual(self.q.receive(), [])
        self.c.now = 30
        again = self.q.receive()
        self.assertEqual([(a.id, a.receive_count) for a in again], [(m.id, 2)])
        self.assertNotEqual(again[0].receipt, m.receipt)

    def test_delete_removes_for_good(self):
        self.q.send("x")
        m = self.q.receive()[0]
        self.assertTrue(self.q.delete(m.receipt))
        self.c.now = 100
        self.assertEqual(self.q.receive(), [])
        self.assertEqual(len(self.q), 0)
        self.assertFalse(self.q.delete(m.receipt), "already deleted")

    def test_stale_receipt_cannot_delete(self):
        self.q.send("x")
        first = self.q.receive()[0]
        self.c.now = 31
        second = self.q.receive()[0]  # a second consumer has it now
        self.assertFalse(self.q.delete(first.receipt))
        self.assertFalse(self.q.change_visibility(first.receipt, 100))
        self.assertTrue(self.q.delete(second.receipt))

    def test_heartbeat_keeps_it_hidden(self):
        self.q.send("x")
        m = self.q.receive()[0]
        for t in (20, 40, 60):
            self.c.now = t
            self.assertTrue(self.q.change_visibility(m.receipt, 30))
            self.assertEqual(self.q.receive(), [])
        self.c.now = 90
        self.assertEqual(len(self.q.receive()), 1)

    def test_change_visibility_can_release_at_once(self):
        self.q.send("x")
        m = self.q.receive()[0]
        self.q.change_visibility(m.receipt, 0)  # "I cannot do this one, give it to someone"
        self.assertEqual(len(self.q.receive()), 1)

    def test_poison_message_goes_to_the_dead_letter_queue(self):
        mid = self.q.send("poison")
        for _ in range(3):
            self.assertEqual([m.body for m in self.q.receive()], ["poison"])
            self.c.now += 31
        self.q.send("fine")
        self.assertEqual([m.body for m in self.q.receive(5)], ["fine"])
        self.assertEqual(self.q.dead, {mid: "poison"})
        self.q.redrive()
        self.assertEqual(self.q.dead, {})
        self.assertEqual([m.body for m in self.q.receive(5)], ["poison"])

    def test_stale_heap_entries_are_skipped(self):
        self.q.send("x")
        m = self.q.receive()[0]
        for t in range(1, 6):
            self.c.now = t
            self.q.change_visibility(m.receipt, 30)  # five heap entries, one current
        self.c.now = 34
        self.assertEqual(self.q.receive(), [])
        self.c.now = 35
        self.assertEqual(len(self.q.receive(10)), 1)


class WorkersTest(unittest.TestCase):
    def test_all_jobs_done_with_no_trouble(self):
        r = simulate(jobs=100, visibility_timeout=60)
        self.assertEqual((r["done"], r["duplicates"], r["left"]), (100, 0, 0))

    def test_slow_jobs_run_twice_without_heartbeat(self):
        r = simulate(jobs=100, visibility_timeout=30)
        self.assertEqual(r["done"], 100)
        self.assertGreater(r["duplicates"], 10)
        self.assertGreater(r["stale_deletes"], 0)

    def test_heartbeat_removes_the_duplicates(self):
        r = simulate(jobs=100, visibility_timeout=30, heartbeat=True)
        self.assertEqual((r["done"], r["duplicates"]), (100, 0))

    def test_crashes_delay_but_lose_nothing(self):
        r = simulate(jobs=100, visibility_timeout=60, heartbeat=True, crash_rate=0.2)
        self.assertGreater(r["crashes"], 10)
        self.assertEqual((r["done"], r["left"]), (100, 0))

    def test_poison_jobs_end_in_the_dead_letter_queue(self):
        r = simulate(jobs=100, visibility_timeout=60, heartbeat=True, poison=2)
        self.assertEqual((r["done"], r["dead"], r["left"]), (98, 2, 0))


if __name__ == "__main__":
    unittest.main()
