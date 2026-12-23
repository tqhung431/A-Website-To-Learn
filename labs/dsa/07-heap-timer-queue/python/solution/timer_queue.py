"""Lab 4.1: a timer queue on a binary min-heap: O(log n) add, cancel and pop.
Reference solution.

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

    def _place(self, i, t):
        self.heap[i] = t
        t.idx = i

    def _sift_up(self, i):
        t = self.heap[i]
        while i > 0:
            parent = (i - 1) // 2
            if not timer_less(t, self.heap[parent]):
                break
            self._place(i, self.heap[parent])  # the parent moves down: a "hole" moves up
            i = parent
        self._place(i, t)

    def _sift_down(self, i):
        t = self.heap[i]
        while True:
            c = 2 * i + 1  # left child
            if c >= self.n:
                break
            if c + 1 < self.n and timer_less(self.heap[c + 1], self.heap[c]):
                c += 1  # the earlier of the two children
            if not timer_less(self.heap[c], t):
                break
            self._place(i, self.heap[c])
            i = c
        self._place(i, t)

    def add(self, t, expires):
        if t.idx is not None:
            return AddResult.ALREADY_QUEUED
        if self.n == len(self.heap):
            return AddResult.FULL
        t.expires = expires & U32
        t.seq = self._next_seq
        self._next_seq = (self._next_seq + 1) & U32
        self.n += 1
        self._place(self.n - 1, t)
        self._sift_up(self.n - 1)
        return AddResult.OK

    def cancel(self, t):
        i = t.idx
        if i is None or i >= self.n or self.heap[i] is not t:
            return False  # not queued, or queued in another queue
        self.n -= 1
        last = self.heap[self.n]
        self.heap[self.n] = None
        t.idx = None
        if last is not t:
            # The last timer fills the hole. It may belong above or below it.
            self._place(i, last)
            if i > 0 and timer_less(last, self.heap[(i - 1) // 2]):
                self._sift_up(i)
            else:
                self._sift_down(i)
        return True

    def pop_expired(self, now):
        t = self.peek()
        if t is None or tick_before(now, t.expires):
            return None
        self.cancel(t)
        return t
