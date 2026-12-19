import random
import unittest

from open_map import U32, OpenMap, Slot, State, hash_golden, hash_identity


def table(n, h=hash_golden):
    return OpenMap([Slot() for _ in range(n)], h)


class TestOpenMap(unittest.TestCase):
    def test_checks_capacity(self):
        for n in (12, 2):
            with self.assertRaises(ValueError):
                table(n)

    def test_put_get_update(self):
        m = table(256)
        self.assertIsNone(m.get(42))
        self.assertTrue(m.put(42, 1))
        self.assertTrue(m.put(7, 2))
        self.assertEqual(m.get(42), 1)
        self.assertTrue(m.put(42, 99))  # update, not a second entry
        self.assertEqual((m.get(42), m.used, m.get(7)), (99, 2, 2))

    def test_any_key_value_is_allowed(self):
        m = table(256)
        self.assertIsNone(m.get(0))  # empty slots hold key 0: must not match
        self.assertTrue(m.put(0, 10))
        self.assertTrue(m.put(U32, 20))
        self.assertEqual((m.get(0), m.get(U32)), (10, 20))

    def test_collisions_and_tombstones(self):
        # With hash_identity and 16 slots, keys 3, 19, 35 all start at slot 3.
        m = table(16, hash_identity)
        self.assertTrue(m.put(3, 30) and m.put(19, 190) and m.put(35, 350))
        self.assertEqual([m.slots[i].key for i in (3, 4, 5)], [3, 19, 35])
        self.assertTrue(m.erase(19))
        self.assertIs(m.slots[4].state, State.DELETED)
        self.assertIsNone(m.get(19))
        self.assertEqual(m.get(35), 350)  # found PAST the tombstone
        self.assertFalse(m.erase(19))
        self.assertEqual((m.used, m.deleted), (2, 1))
        self.assertTrue(m.put(51, 510))  # a new key reuses the tombstone at 4
        self.assertEqual((m.slots[4].state, m.slots[4].key, m.deleted), (State.USED, 51, 0))
        self.assertTrue(m.put(35, 351))  # an update must not create a duplicate
        self.assertEqual((m.used, m.get(35)), (3, 351))

    def test_probe_wraps_around_the_end(self):
        m = table(8, hash_identity)
        self.assertTrue(m.put(7, 1))  # slot 7
        self.assertTrue(m.put(15, 2))  # slot 7 taken: wraps to slot 0
        self.assertEqual((m.slots[0].state, m.slots[0].key, m.get(15)), (State.USED, 15, 2))

    def test_load_limit(self):
        m = table(16)
        self.assertEqual(m.max_used, 12)
        for k in range(12):
            self.assertTrue(m.put(k * 1000, k))
        self.assertFalse(m.put(5, 5))
        self.assertTrue(m.put(0, 77))  # updating an existing key still works
        self.assertTrue(m.erase(3000))
        self.assertTrue(m.put(5, 5))  # room again

    def test_table_without_empty_slots(self):
        # Lookups must end even if only tombstones and used slots remain.
        m = table(4, hash_identity)
        for k in range(3):
            m.put(k, k)
        m.erase(0)
        m.put(3, 3)  # goes to slot 3: now no empty slot at all
        self.assertIsNone(m.get(0))
        self.assertIsNone(m.get(4))
        self.assertLessEqual(m.probes(4), 4)

    def test_matches_reference_model(self):
        m, model, rng = table(256), {}, random.Random(7)
        for _ in range(50_000):
            key, v = rng.randrange(300) * 64, rng.getrandbits(32)
            op = rng.randrange(3)
            if op == 0:
                if m.put(key, v):
                    model[key] = v
                else:
                    self.assertNotIn(key, model, f"put refused an existing key {key}")
            elif op == 1:
                self.assertEqual(m.erase(key), model.pop(key, None) is not None, key)
            else:
                self.assertEqual(m.get(key), model.get(key), key)
        self.assertLessEqual(m.used, m.max_used)

    def test_golden_hash_spreads_aligned_keys(self):
        m = table(256)
        for k in range(128):
            m.put(k * 64, k)  # keys 0, 64, 128, ...: like aligned addresses
        self.assertEqual(m.used, 128)
        total = sum(m.probes(k * 64) for k in range(128))
        self.assertLess(total, 128 * 2, "fewer than 2 probes per key expected")


if __name__ == "__main__":
    unittest.main()
