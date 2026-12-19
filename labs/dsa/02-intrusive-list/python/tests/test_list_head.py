import unittest

from list_head import ListHead


class Task:
    """One task can sit on two lists at once: the run queue and the list of all tasks."""

    def __init__(self, name, prio=0):
        self.name, self.prio = name, prio
        self.run = ListHead(self)
        self.all = ListHead(self)


def consistent(h):
    """Walk forward: every next.prev points back, and we come home."""
    p = h
    for _ in range(1000):
        nxt = p.next
        if nxt is None or nxt.prev is not p:
            return False
        p = nxt
        if p is h:
            return True
    return False


def names(h):
    assert consistent(h), "list is broken"
    return "".join(t.name for t in h)


def tasks(prios):
    return [Task(chr(ord("a") + i), p) for i, p in enumerate(prios)]


class TestListHead(unittest.TestCase):
    def test_empty_list(self):
        h = ListHead()  # __init__ calls your init()
        self.assertIs(h.next, h)
        self.assertIs(h.prev, h)
        self.assertTrue(h.empty())
        self.assertTrue(consistent(h))
        self.assertEqual(list(h), [])

    def test_add_tail_is_fifo_add_is_lifo(self):
        q, s = ListHead(), ListHead()
        for t in tasks([0, 0, 0]):
            q.add_tail(t.run)
            s.add(t.all)
        self.assertFalse(q.empty())
        self.assertEqual(names(q), "abc")
        self.assertEqual(names(s), "cba")
        self.assertEqual(q.prev.owner.name, "c")  # walking backwards works too

    def test_delete_unlinks_and_poisons(self):
        q = ListHead()
        t = tasks([0, 0, 0])
        for x in t:
            q.add_tail(x.run)
        t[1].run.delete()
        self.assertIsNone(t[1].run.next)
        self.assertIsNone(t[1].run.prev)
        self.assertEqual(names(q), "ac")
        t[0].run.delete()
        t[2].run.delete()
        self.assertTrue(q.empty())
        self.assertTrue(consistent(q))

    def test_sorted_insert_and_removal(self):
        q, everyone = ListHead(), ListHead()
        t = tasks([3, 1, 2, 1, 3, 0])
        for x in t:
            everyone.add_tail(x.all)
        for x in everyone:
            # keep the run queue sorted by prio; equal prios keep arrival order
            after = next((y for y in q if y.prio > x.prio), None)
            (after.run if after else q).add_tail(x.run)  # "before after"
        self.assertEqual(names(q), "fbdcae")  # prio 0: f; 1: b d; 2: c; 3: a e
        for x in q:  # deleting while walking: the iterator reads next first
            if x.prio == 1:
                x.run.delete()
        self.assertEqual(names(q), "fcae")
        self.assertEqual(names(everyone), "abcdef")  # the other list is untouched

    def test_move_between_lists(self):
        # A task moves from the ready list to a wait list and back: delete + add_tail.
        ready, wait = ListHead(), ListHead()
        t = tasks([0, 0, 0, 0])
        for x in t:
            ready.add_tail(x.run)
        t[2].run.delete()
        wait.add_tail(t[2].run)
        t[0].run.delete()
        wait.add(t[0].run)
        self.assertEqual(names(ready), "bd")
        self.assertEqual(names(wait), "ac")
        t[2].run.delete()
        ready.add_tail(t[2].run)
        self.assertEqual(names(ready), "bdc")
        self.assertEqual(names(wait), "a")


if __name__ == "__main__":
    unittest.main()
