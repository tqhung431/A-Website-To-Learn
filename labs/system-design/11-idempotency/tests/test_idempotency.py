import sqlite3
import unittest

from idempotency import IdempotencyStore, Mismatch, connect, consume, fingerprint, handle, place_order, relay


class FakeClock:
    def __init__(self):
        self.now = 1000.0

    def __call__(self):
        return self.now


class StoreTest(unittest.TestCase):
    def setUp(self):
        self.c = FakeClock()
        self.s = IdempotencyStore(connect(), ttl=3600, lock_timeout=60, clock=self.c)

    def test_first_use_is_new_then_in_progress(self):
        self.assertEqual(self.s.begin("k", "fp"), ("new", None))
        self.assertEqual(self.s.begin("k", "fp"), ("in_progress", None))

    def test_done_returns_the_stored_response(self):
        self.s.begin("k", "fp")
        self.s.complete("k", [200, {"charge": "ch_1"}])
        self.assertEqual(self.s.begin("k", "fp"), ("done", [200, {"charge": "ch_1"}]))

    def test_other_body_is_a_mismatch(self):
        self.s.begin("k", "fp")
        self.s.complete("k", [200, {}])
        with self.assertRaises(Mismatch):
            self.s.begin("k", "other")

    def test_abandon_lets_a_retry_run(self):
        self.s.begin("k", "fp")
        self.s.abandon("k")
        self.assertEqual(self.s.begin("k", "fp"), ("new", None))

    def test_a_dead_owner_loses_the_lock(self):
        self.s.begin("k", "fp")
        self.c.now += 59
        self.assertEqual(self.s.begin("k", "fp"), ("in_progress", None))
        self.c.now += 1
        self.assertEqual(self.s.begin("k", "fp"), ("new", None))

    def test_done_keys_do_not_lose_their_lock(self):
        self.s.begin("k", "fp")
        self.s.complete("k", [200, "ok"])
        self.c.now += 600
        self.assertEqual(self.s.begin("k", "fp"), ("done", [200, "ok"]))

    def test_keys_expire_after_ttl(self):
        self.s.begin("k", "fp")
        self.s.complete("k", [200, "ok"])
        self.c.now += 3600
        self.assertEqual(self.s.begin("k", "another body is fine now"), ("new", None))


class HandleTest(unittest.TestCase):
    def setUp(self):
        self.s = IdempotencyStore(connect(), clock=FakeClock())
        self.charges = []

    def charge(self, body):
        self.charges.append(body)
        return {"charge": len(self.charges)}

    def test_retry_gets_the_same_answer_and_charges_once(self):
        body = {"amount": 500, "currency": "vnd"}
        first = handle(self.s, "k1", body, self.charge)
        again = handle(self.s, "k1", {"currency": "vnd", "amount": 500}, self.charge)
        self.assertEqual(first, (200, {"charge": 1}))
        self.assertEqual(again, first)
        self.assertEqual(len(self.charges), 1)

    def test_status_codes(self):
        handle(self.s, "k1", {"amount": 500}, self.charge)
        self.assertEqual(handle(self.s, "k1", {"amount": 900}, self.charge)[0], 422)
        self.s.begin("k2", fingerprint({"amount": 1}))  # someone else is running k2
        self.assertEqual(handle(self.s, "k2", {"amount": 1}, self.charge)[0], 409)

    def test_failure_is_not_remembered(self):
        def broken(body):
            raise ConnectionError("card network down")
        with self.assertRaises(ConnectionError):
            handle(self.s, "k1", {"amount": 500}, broken)
        self.assertEqual(handle(self.s, "k1", {"amount": 500}, self.charge),
                         (200, {"charge": 1}))


class OutboxTest(unittest.TestCase):
    def setUp(self):
        self.db = connect()
        self.inbox = connect()
        self.published = []

    def publish(self, mid, topic, payload):
        self.published.append((mid, topic, payload))

    def test_order_and_event_are_one_transaction(self):
        place_order(self.db, "o1", "book", 2)
        with self.assertRaises(sqlite3.IntegrityError):
            place_order(self.db, "o1", "book", 2)  # duplicate id: neither row is written
        self.assertEqual(self.db.execute("SELECT count(*) FROM orders").fetchone()[0], 1)
        self.assertEqual(self.db.execute("SELECT count(*) FROM outbox").fetchone()[0], 1)

    def test_relay_publishes_in_order_once(self):
        for i in range(3):
            place_order(self.db, f"o{i}", "book", i + 1)
        self.assertEqual(relay(self.db, self.publish), 3)
        self.assertEqual(relay(self.db, self.publish), 0)
        self.assertEqual([p[2]["order"] for p in self.published], ["o0", "o1", "o2"])
        self.assertEqual(self.published[0][1], "order_placed")

    def test_a_failed_publish_stays_unsent(self):
        place_order(self.db, "o1", "book", 1)
        place_order(self.db, "o2", "book", 1)

        def flaky(mid, topic, payload):
            if payload["order"] == "o2":
                raise ConnectionError("broker down")
            self.publish(mid, topic, payload)
        with self.assertRaises(ConnectionError):
            relay(self.db, flaky)
        self.assertEqual(relay(self.db, self.publish), 1)
        self.assertEqual([p[2]["order"] for p in self.published], ["o1", "o2"])

    def test_consumer_deduplicates(self):
        payload = {"order": "o1", "item": "book", "qty": 2}
        self.assertTrue(consume(self.inbox, 7, payload))
        self.assertFalse(consume(self.inbox, 7, payload))
        self.assertTrue(consume(self.inbox, 8, payload))
        self.assertEqual(self.inbox.execute("SELECT qty FROM reserved WHERE item = 'book'")
                         .fetchone()[0], 4)


if __name__ == "__main__":
    unittest.main()
