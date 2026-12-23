"""Lab 4.1: a timer queue on a binary min-heap: O(log n) add, cancel and pop.

Timers are the caller's objects (in C: embedded in driver structs); the queue only holds
references to them in a fixed-size heap array that never grows past its capacity. Every
timer remembers its own position in the heap (idx), which is what makes cancel O(log n).
"""
from enum import Enum

U32 = 0xFFFF_FFFF


class Timer:
    def __init__(self, data=None):
        self.expires = 0  # tick at which the timer fires; may wrap around 2**32
        self.seq = 0  # set by add(): breaks ties, so equal deadlines fire in add order
        self.idx = None  # position in the heap, None when not queued
        self.data = data  # yours


def tick_before(a, b):
    """a is before b on a 32-bit tick counter that wraps: the difference, as signed."""
    return ((a - b) & U32) >= 1 << 31


def timer_less(a, b):
    if a.expires != b.expires:
        return tick_before(a.expires, b.expires)
    return tick_before(a.seq, b.seq)


class AddResult(Enum):
    OK = 0
    ALREADY_QUEUED = 1
    FULL = 2


class TimerQueue:
    def __init__(self, cap):
        self.heap = [None] * cap  # heap[0] fires first; only heap[:n] is used
        self.n = 0
        self._next_seq = 0

    def __len__(self):
        return self.n

    def peek(self):
        """The earliest timer, or None."""
        return self.heap[0] if self.n else None

    def check(self):
        """Given: heap property and idx fields valid?"""
        for i in range(self.n):
            t = self.heap[i]
            if t.idx != i or (i and timer_less(t, self.heap[(i - 1) // 2])):
                return False
        return True

    # TODO (Lab 4.1). Children of i: 2i + 1 and 2i + 2; parent: (i - 1) // 2.
    #
    # _place(i, t):    heap[i] = t and t.idx = i. Make EVERY move go through it, so an idx
    #                  can never go stale.
    # _sift_up(i):     move heap[i] up while it is earlier (timer_less) than its parent.
    # _sift_down(i):   move heap[i] down while the earlier of its children is earlier.
    # add(t, expires): ALREADY_QUEUED if t.idx is not None, FULL if n == capacity. Set
    #                  expires and seq (self._next_seq, then advance it modulo 2**32), place it at the end,
    #                  sift up -> OK.
    # cancel(t):       False if not queued in THIS queue (t.idx is None, or heap[t.idx] is
    #                  not t: it may sit at that index in another queue). Otherwise take the LAST timer out, put it in t's
    #                  slot and sift it up OR down (it may belong either way); t.idx = None.
    # pop_expired(now): the earliest timer if it is due (not tick_before(now, expires)),
    #                  taken off the queue; else None.

    def _place(self, i, t):
        raise NotImplementedError("_place")

    def _sift_up(self, i):
        raise NotImplementedError("_sift_up")

    def _sift_down(self, i):
        raise NotImplementedError("_sift_down")

    def add(self, t, expires):
        raise NotImplementedError("add")

    def cancel(self, t):
        raise NotImplementedError("cancel")

    def pop_expired(self, now):
        raise NotImplementedError("pop_expired")
