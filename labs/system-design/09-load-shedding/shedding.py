"""Lab 4.2: shed load before the server falls over.

A server that accepts everything into an unbounded queue at 120 % load does not serve
100 % of its capacity: the queue grows, every request waits longer than its client is
willing to, and the server spends its capacity on answers nobody reads (goodput -> 0).

Two defences:

  CoDelQueue  bound the time spent in the queue, not its length: when the queue has not been
              empty for a whole `interval`, it is a standing queue, and requests get only
              `target` seconds to be picked up (the variant described in "Fail at scale",
              ACM Queue 2015, after CoDel by Nichols and Jacobson, 2012).
  AIMDLimit   an adaptive limit on requests in flight: grow it by one per "round" while
              latency is good, cut it by a factor when latency is bad or a request fails,
              like TCP's congestion window. Requests above the limit are refused at once.
"""
import collections
import time


class FifoQueue:
    """Given: the default, an unbounded first-in first-out queue."""

    def __init__(self, clock=time.monotonic):
        self.items = collections.deque()
        self.dropped = 0

    def put(self, item):
        self.items.append(item)

    def get(self):
        return self.items.popleft() if self.items else None

    def __len__(self):
        return len(self.items)


class CoDelQueue:
    """A FIFO queue whose items expire: after `interval` seconds if the queue has been empty
    within the last `interval`, after `target` seconds if it has not (a standing queue).

    The timeout is chosen when an item is put. get() drops expired items from the head
    (counting them in `dropped`) and returns the first live one, or None.
    """

    def __init__(self, target=0.05, interval=0.5, clock=time.monotonic):
        """Given."""
        self.target = target
        self.interval = interval
        self.clock = clock
        self.items = collections.deque()  # (item, deadline)
        self.last_empty = clock()
        self.dropped = 0

    def put(self, item):
        """Queue the item with a deadline of now + target or now + interval."""
        # TODO: now = clock(). If the queue is empty, it is empty now: last_empty = now.
        # TODO: Standing queue (now - last_empty > interval): timeout = target, else interval.
        # TODO: Append (item, now + timeout).
        raise NotImplementedError("put")

    def get(self):
        """The oldest item still within its deadline, or None. Expired ones are dropped."""
        # TODO: Pop from the left while the head's deadline has passed (dropped += 1).
        # TODO: Whenever the queue is (or becomes) empty, set last_empty = now.
        raise NotImplementedError("get")

    def __len__(self):
        return len(self.items)


class AIMDLimit:
    """At most int(limit) requests in flight. Each good completion adds 1/limit (so about
    +1 per round of `limit` completions); a slow (> latency_target) or failed one multiplies
    the limit by `backoff`. The limit stays within [min_limit, max_limit]."""

    def __init__(self, initial=10, min_limit=1, max_limit=1000, backoff=0.9,
                 latency_target=0.2):
        """Given."""
        self.limit = float(initial)
        self.min_limit = min_limit
        self.max_limit = max_limit
        self.backoff = backoff
        self.latency_target = latency_target
        self.inflight = 0
        self.rejected = 0

    def try_start(self):
        """Admit a request (True, and count it in flight) or refuse it (False)."""
        # TODO: Refuse (rejected += 1) when inflight >= int(limit); else inflight += 1.
        raise NotImplementedError("try_start")

    def finish(self, latency, ok=True):
        """A request admitted by try_start() is done after `latency` seconds."""
        # TODO: inflight -= 1. Bad (not ok, or latency > latency_target): limit *= backoff.
        # TODO: Good: limit += 1 / limit. Clamp to [min_limit, max_limit].
        raise NotImplementedError("finish")
