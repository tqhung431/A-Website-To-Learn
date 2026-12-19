import random
import unittest

from replication import Primary, Replica, Router, Session


class FakeClock:
    def __init__(self):
        self.now = 0.0

    def __call__(self):
        return self.now


class ReplicaTest(unittest.TestCase):
    def setUp(self):
        self.c = FakeClock()
        self.p = Primary(self.c)
        self.r = Replica(self.p, lag=1.0, clock=self.c)

    def test_applies_after_lag(self):
        self.p.write("k", "v1")
        self.assertEqual(self.r.get("k"), (None, 0))
        self.c.now = 1.0
        self.assertEqual(self.r.get("k"), ("v1", 1))
        self.assertEqual(self.r.applied_lsn, 1)

    def test_applies_in_order_and_stops_at_the_first_too_recent(self):
        self.p.write("a", 1)
        self.c.now = 0.5
        self.p.write("b", 2)
        self.c.now = 1.2
        self.r.catch_up()
        self.assertEqual(self.r.applied_lsn, 1)
        self.assertEqual(self.r.get("b"), (None, 0))
        self.c.now = 1.5
        self.assertEqual(self.r.get("b"), (2, 2))

    def test_later_writes_win(self):
        self.p.write("k", "old")
        self.p.write("k", "new")
        self.c.now = 5
        self.assertEqual(self.r.get("k"), ("new", 2))


class RouterTest(unittest.TestCase):
    def setUp(self):
        self.c = FakeClock()
        self.p = Primary(self.c)
        self.fast = Replica(self.p, lag=0.1, name="fast", clock=self.c)
        self.slow = Replica(self.p, lag=10, name="slow", clock=self.c)
        self.router = Router(self.p, [self.fast, self.slow], random.Random(1))
        self.s = Session()

    def test_write_records_the_lsn(self):
        self.p.write("other", 0)
        self.assertEqual(self.router.write(self.s, "k", "v"), 2)
        self.assertEqual(self.s.last_write, 2)

    def test_read_your_writes_falls_back_to_the_primary(self):
        self.router.write(self.s, "k", "v")
        self.assertEqual(self.router.read(self.s, "k", "read_your_writes"), ("v", 1))
        self.assertEqual(self.router.reads, {"primary": 1, "replica": 0})

    def test_read_your_writes_uses_a_replica_that_has_caught_up(self):
        self.router.write(self.s, "k", "v")
        self.c.now = 0.2  # fast has it, slow does not
        for _ in range(20):
            self.assertEqual(self.router.read(self.s, "k", "read_your_writes"), ("v", 1))
        self.assertEqual(self.router.reads, {"primary": 0, "replica": 20})

    def test_any_can_be_stale(self):
        self.router.write(self.s, "k", "v")
        self.c.now = 0.2
        got = {self.router.read(self.s, "k", "any") for _ in range(50)}
        self.assertEqual(got, {("v", 1), (None, 0)})

    def test_monotonic_never_goes_back(self):
        writer = Session()
        self.router.write(writer, "k", "v1")
        self.c.now = 0.2
        versions = [self.router.read(self.s, "k", "monotonic")[1] for _ in range(50)]
        first_new = versions.index(1) if 1 in versions else len(versions)
        self.assertTrue(all(v == 1 for v in versions[first_new:]), versions)
        self.assertLess(first_new, len(versions), "the fast replica is up to date")

    def test_session_read_raises_last_read_to_the_node(self):
        self.p.write("a", 1)
        self.p.write("b", 2)
        self.c.now = 0.2
        self.router.read(self.s, "a", "session")
        self.assertEqual(self.s.last_read, 2, "the replica had applied LSN 2, not just a's 1")

    def test_session_mode_has_both_guarantees(self):
        rng = random.Random(7)
        for step in range(500):
            self.c.now = step * 0.05
            if rng.random() < 0.3:
                lsn = self.router.write(self.s, "me", step)
            elif self.s.last_write:
                _, version = self.router.read(self.s, "me", "session")
                self.assertEqual(version, lsn)
        self.assertGreater(self.router.reads["replica"], self.router.reads["primary"])

    def test_primary_mode(self):
        self.router.write(self.s, "k", "v")
        self.assertEqual(self.router.read(Session(), "k", "primary"), ("v", 1))
        self.assertEqual(self.router.reads["primary"], 1)


if __name__ == "__main__":
    unittest.main()
