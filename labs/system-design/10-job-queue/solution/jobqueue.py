"""Lab 5.1: a job queue with visibility timeouts (the model of Amazon SQS).

A message is never handed out and forgotten. receive() hides it for `visibility_timeout`
seconds and returns a *receipt*; the consumer deletes it with that receipt once the work
is done. A consumer that crashes or takes too long never deletes it, so the message becomes
visible again and another consumer gets it: delivery is at least once, and duplicates are
possible. A message received `max_receives` times without being deleted is a poison
message: it goes to the dead-letter queue instead of being handed out again.

Messages wait in a heap ordered by the time they become visible. Changing a message's
time pushes a new heap entry; old entries are skipped when popped (lazy deletion).
"""
import dataclasses
import heapq
import itertools
import time


@dataclasses.dataclass
class Message:
    """What a consumer gets from receive()."""
    id: int
    body: object
    receipt: str
    receive_count: int


@dataclasses.dataclass
class _Entry:
    body: object
    visible_at: float
    receive_count: int = 0
    receipt: str = ""


class JobQueue:
    def __init__(self, visibility_timeout=30.0, max_receives=5, clock=time.monotonic):
        """Given."""
        self.visibility_timeout = visibility_timeout
        self.max_receives = max_receives
        self.clock = clock
        self.entries = {}  # id -> _Entry, for every message not deleted or dead
        self.heap = []  # (visible_at, id); stale when it no longer matches entries[id]
        self.dead = {}  # id -> body: the dead-letter queue
        self.ids = itertools.count(1)

    def _schedule(self, mid, visible_at):
        """Given: (re)set when message `mid` becomes visible."""
        self.entries[mid].visible_at = visible_at
        heapq.heappush(self.heap, (visible_at, mid))

    def send(self, body, delay=0.0):
        """Add a message, visible after `delay` seconds. Returns its id."""
        mid = next(self.ids)
        self.entries[mid] = _Entry(body, 0.0)
        self._schedule(mid, self.clock() + delay)
        return mid

    def receive(self, max_messages=1, visibility_timeout=None):
        """Up to `max_messages` visible messages, each hidden for `visibility_timeout`
        (default: the queue's) and given a new receipt. Poison messages go to `dead`."""
        now = self.clock()
        vt = self.visibility_timeout if visibility_timeout is None else visibility_timeout
        out = []
        while len(out) < max_messages and self.heap and self.heap[0][0] <= now:
            visible_at, mid = heapq.heappop(self.heap)
            e = self.entries.get(mid)
            if e is None or e.visible_at != visible_at:
                continue
            if e.receive_count >= self.max_receives:
                self.dead[mid] = e.body
                del self.entries[mid]
                continue
            e.receive_count += 1
            e.receipt = f"{mid}-{e.receive_count}"
            self._schedule(mid, now + vt)
            out.append(Message(mid, e.body, e.receipt, e.receive_count))
        return out

    def _current(self, receipt):
        """The id of the message whose *latest* receipt this is, else None."""
        mid = int(receipt.split("-")[0])
        e = self.entries.get(mid)
        return mid if e is not None and e.receipt == receipt else None

    def delete(self, receipt):
        """The work is done: remove the message. False if the receipt is stale (the message
        was handed out again since, or is already gone)."""
        mid = self._current(receipt)
        if mid is None:
            return False
        del self.entries[mid]
        return True

    def change_visibility(self, receipt, timeout):
        """Heartbeat: still working, hide the message for `timeout` more seconds from now.
        False if the receipt is stale."""
        mid = self._current(receipt)
        if mid is None:
            return False
        self._schedule(mid, self.clock() + timeout)
        return True

    def redrive(self):
        """Given: send every dead-letter message back to the queue, with a fresh count."""
        for mid, body in list(self.dead.items()):
            del self.dead[mid]
            self.send(body)

    def __len__(self):
        """Given: messages waiting or in flight (not deleted, not dead)."""
        return len(self.entries)
