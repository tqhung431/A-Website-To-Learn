import unittest

from lease import FencedResource, LeaseStore, LocalLease
from sim import run


class FakeClock:
    def __init__(self):
        self.now = 0.0

    def __call__(self):
        return self.now


class LeaseStoreTest(unittest.TestCase):
    def setUp(self):
        self.c = FakeClock()
        self.s = LeaseStore(self.c)

    def test_one_holder_at_a_time(self):
        self.assertEqual(self.s.acquire("L", "a", 10), 1)
        self.assertIsNone(self.s.acquire("L", "b", 10))
        self.assertEqual(self.s.holder("L"), "a")

    def test_expired_lease_goes_to_the_next_with_a_larger_token(self):
        self.s.acquire("L", "a", 10)
        self.c.now = 10
        self.assertIsNone(self.s.holder("L"))
        self.assertEqual(self.s.acquire("L", "b", 10), 2)
        self.c.now = 25
        self.assertEqual(self.s.acquire("L", "a", 10), 3, "tokens never repeat, even for a")

    def test_renew_extends_only_for_the_holder(self):
        t = self.s.acquire("L", "a", 10)
        self.c.now = 8
        self.assertTrue(self.s.renew("L", "a", t, 10))
        self.c.now = 17
        self.assertEqual(self.s.holder("L"), "a")
        self.assertFalse(self.s.renew("L", "b", t, 10))
        self.assertFalse(self.s.renew("L", "a", t + 1, 10))

    def test_cannot_renew_an_expired_lease(self):
        t = self.s.acquire("L", "a", 10)
        self.c.now = 10
        self.assertFalse(self.s.renew("L", "a", t, 10))

    def test_cannot_renew_after_someone_else_took_it(self):
        t = self.s.acquire("L", "a", 10)
        self.c.now = 11
        self.s.acquire("L", "b", 10)
        self.assertFalse(self.s.renew("L", "a", t, 10))
        self.assertEqual(self.s.holder("L"), "b")

    def test_release(self):
        t = self.s.acquire("L", "a", 10)
        self.assertFalse(self.s.release("L", "b", t))
        self.assertTrue(self.s.release("L", "a", t))
        self.assertEqual(self.s.acquire("L", "b", 10), 2)

    def test_names_are_independent(self):
        self.assertEqual(self.s.acquire("x", "a", 10), 1)
        self.assertEqual(self.s.acquire("y", "b", 10), 1)


class LocalLeaseTest(unittest.TestCase):
    def test_valid_until_ttl_minus_drift(self):
        lease = LocalLease(100.0, 10, max_drift=0.2)
        self.assertTrue(lease.valid(107.9))
        self.assertFalse(lease.valid(108.0))
        self.assertFalse(LocalLease(100.0, 10).valid(110.0))


class FencedResourceTest(unittest.TestCase):
    def test_lower_tokens_are_refused(self):
        r = FencedResource()
        self.assertTrue(r.write("k", "a1", 1))
        self.assertTrue(r.write("k", "b", 2))
        self.assertFalse(r.write("k", "a2", 1))
        self.assertTrue(r.write("k", "b2", 2), "the same token may write again")
        self.assertEqual((r.data["k"], r.highest, r.rejected), ("b2", 2, 1))

    def test_without_fencing_anything_goes(self):
        r = FencedResource(fencing=False)
        r.write("k", "b", 2)
        self.assertTrue(r.write("k", "a", 1))
        self.assertEqual(r.data["k"], "a")


class ScenarioTest(unittest.TestCase):
    def test_expiry_check_stops_a_cut_off_leader(self):
        self.assertGreater(run(check_expiry=False, fencing=False, partition=(5, 25))["stale"], 10)
        self.assertEqual(run(fencing=False, partition=(5, 25))["stale"], 0)

    def test_a_pause_beats_the_expiry_check_but_not_fencing(self):
        self.assertEqual(run(fencing=False, pause=(5.15, 20))["stale"], 1)
        r = run(pause=(5.15, 20))
        self.assertEqual((r["stale"], r["rejected"]), (0, 1))

    def test_drift_margin_covers_a_slow_clock(self):
        self.assertGreater(run(fencing=False, partition=(5, 25), a_clock=0.75)["stale"], 0)
        self.assertEqual(run(fencing=False, partition=(5, 25), a_clock=0.75,
                             max_drift=0.25)["stale"], 0)


if __name__ == "__main__":
    unittest.main()
