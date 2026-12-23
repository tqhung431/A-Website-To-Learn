import random
import unittest

from timer_queue import U32, AddResult, Timer, TimerQueue, tick_before


def timers(n):
    return [Timer(i) for i in range(n)]


class TestTimerQueue(unittest.TestCase):
    def test_pops_in_deadline_order(self):
        q, t = TimerQueue(64), timers(5)
        for x, e in zip(t, [50, 10, 30, 20, 40]):
            self.assertIs(q.add(x, e), AddResult.OK)
        self.assertTrue(q.check())
        self.assertIs(q.peek(), t[1])
        self.assertIsNone(q.pop_expired(5))  # nothing due yet
        self.assertEqual(len(q), 5)
        for want in (10, 20, 30, 40, 50):
            x = q.pop_expired(100)
            self.assertEqual((x.expires, x.idx), (want, None))
            self.assertTrue(q.check())
        self.assertIsNone(q.pop_expired(100))

    def test_due_exactly_at_expires(self):
        q, (t,) = TimerQueue(1), timers(1)
        q.add(t, 1000)
        self.assertIsNone(q.pop_expired(999))
        self.assertIs(q.pop_expired(1000), t)

    def test_equal_deadlines_fire_in_add_order(self):
        q, t = TimerQueue(8), timers(8)
        for x in t:
            q.add(x, 7)
        order = []
        while (x := q.pop_expired(7)) is not None:
            order.append(x.data)
        self.assertEqual(order, list(range(8)))

    def test_tick_counter_wraps_around(self):
        q, t = TimerQueue(4), timers(4)
        # now = 2**32 - 11: deadlines 3 and 10 come AFTER the wrap, i.e. later.
        for x, e in zip(t, [10, U32, 3, U32 - 5]):
            q.add(x, e)
        self.assertIs(q.peek(), t[3])  # a plain `<` would pick 3
        self.assertIs(q.pop_expired(U32 - 1), t[3])
        self.assertIsNone(q.pop_expired(U32 - 1))
        self.assertEqual([q.pop_expired(20) for _ in range(3)], [t[1], t[2], t[0]])

    def test_error_cases(self):
        q, t = TimerQueue(3), timers(4)
        self.assertFalse(q.cancel(t[0]))  # never queued
        self.assertIs(q.add(t[0], 5), AddResult.OK)
        self.assertIs(q.add(t[0], 6), AddResult.ALREADY_QUEUED)
        # t[0] is queued in q at index 0, and `other` also has a timer at index 0: only
        # checking other.heap[idx] is t can tell that t[0] is not in `other`.
        other, x = TimerQueue(4), Timer(9)
        self.assertIs(other.add(x, 9), AddResult.OK)
        self.assertFalse(other.cancel(t[0]))
        self.assertTrue(len(other) == 1 and other.peek() is x and x.idx == 0 and t[0].idx == 0)
        self.assertIs(q.add(t[1], 5), AddResult.OK)
        self.assertIs(q.add(t[2], 5), AddResult.OK)
        self.assertIs(q.add(t[3], 5), AddResult.FULL)
        self.assertIsNone(t[3].idx)
        self.assertTrue(q.cancel(t[1]))
        self.assertFalse(q.cancel(t[1]))
        self.assertIs(q.add(t[3], 5), AddResult.OK)  # room again
        self.assertEqual(len(q), 3)
        self.assertTrue(q.check())

    def test_cancel_may_need_sift_up(self):
        # Heap after adding 1,10,2,11,12,3,4: [1, 10, 2, 11, 12, 3, 4]. Cancelling 12
        # (index 4) moves the last timer (4) under parent 10: it must sift UP, not down.
        q, t = TimerQueue(7), timers(7)
        for x, e in zip(t, [1, 10, 2, 11, 12, 3, 4]):
            q.add(x, e)
        self.assertEqual(t[4].idx, 4)
        self.assertTrue(q.cancel(t[4]))
        self.assertTrue(q.check())
        self.assertEqual(t[6].idx, 1)
        self.assertEqual([q.pop_expired(100).expires for _ in range(6)], [1, 2, 3, 4, 10, 11])

    def test_matches_reference_model(self):
        # Random add / cancel / pop, compared with a brute-force model.
        n = 64
        q, t, rng = TimerQueue(n), timers(n), random.Random(11)
        now = U32 - 3000  # the tick counter wraps mid-test
        model, seq = {}, 0  # timer index -> (expires, seq) while queued
        for op in range(20_000):
            i = rng.randrange(n)
            r = rng.randrange(4)
            if r < 2:
                e = (now + rng.randrange(2000)) & U32
                got = q.add(t[i], e)
                if i in model:
                    self.assertIs(got, AddResult.ALREADY_QUEUED, op)
                else:
                    self.assertIs(got, AddResult.OK, op)
                    model[i] = (e, seq)
                    seq += 1
            elif r == 2:
                self.assertEqual(q.cancel(t[i]), model.pop(i, None) is not None, op)
            else:
                now = (now + rng.randrange(40)) & U32
                due = [k for k, (e, _) in model.items() if not tick_before(now, e)]
                best = None
                for k in due:  # earliest by wrapping tick, then by seq
                    if best is None or tick_before(model[k][0], model[best][0]) or (
                            model[k][0] == model[best][0] and model[k][1] < model[best][1]):
                        best = k
                got = q.pop_expired(now)
                self.assertIs(got, None if best is None else t[best], op)
                model.pop(best, None)
            self.assertTrue(q.check(), f"heap broken after op {op}")

    def test_periodic_timers_fire_on_time(self):
        # A tick handler drives 20 periodic timers for 30 000 ticks.
        q, t = TimerQueue(20), timers(20)
        period = [3 + i * 7 for i in range(20)]
        fired = [0] * 20
        for x, p in zip(t, period):
            q.add(x, p)
        for now in range(1, 30_001):
            while (x := q.pop_expired(now)) is not None:
                self.assertEqual(x.expires, now, f"timer {x.data} late")
                fired[x.data] += 1
                q.add(x, x.expires + period[x.data])  # re-arm from the deadline: no drift
        self.assertEqual(fired, [30_000 // p for p in period])

