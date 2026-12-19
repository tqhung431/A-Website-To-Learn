"""Lab 3.2: a circuit breaker and a bulkhead.

A circuit breaker stops calling a dependency that keeps failing, so callers fail fast
instead of each waiting for a timeout, and the dependency gets room to recover:

  CLOSED --(failure rate >= threshold over the last `window` calls)--> OPEN
  OPEN --(open_for seconds)--> HALF_OPEN: let `trial_calls` requests through
  HALF_OPEN --(all trials succeed)--> CLOSED     HALF_OPEN --(any trial fails)--> OPEN

A bulkhead caps how many calls to one dependency run at once, so a slow dependency can
take at most its share of the workers, not all of them.
"""
import asyncio
import collections
import time

CLOSED, OPEN, HALF_OPEN = "closed", "open", "half_open"


class CircuitOpen(Exception):
    """The breaker refused the call without trying it."""


class CircuitBreaker:
    def __init__(self, failure_rate=0.5, window=20, min_calls=10, open_for=30.0,
                 trial_calls=3, clock=time.monotonic):
        """Given."""
        self.failure_rate = failure_rate
        self.window = window
        self.min_calls = min_calls
        self.open_for = open_for
        self.trial_calls = trial_calls
        self.clock = clock
        self.state = CLOSED
        self.results = collections.deque(maxlen=window)  # True = success, closed state only
        self.opened_at = 0.0
        self.trials_started = 0
        self.trials_ok = 0
        self.transitions = []  # (time, new state), for the demo and the tests

    def _go(self, state):
        """Given: change state and reset what the new state counts."""
        self.state = state
        self.transitions.append((self.clock(), state))
        if state == OPEN:
            self.opened_at = self.clock()
        elif state == HALF_OPEN:
            self.trials_started = self.trials_ok = 0
        else:
            self.results.clear()

    def allow(self):
        """May a call go through now? In HALF_OPEN, each True starts one of the trials."""
        # TODO: OPEN: once open_for has passed, go to HALF_OPEN (and continue as HALF_OPEN),
        # TODO: else refuse. HALF_OPEN: allow while trials_started < trial_calls.
        raise NotImplementedError("allow")

    def record(self, ok):
        """The outcome of a call that allow() let through."""
        # TODO: CLOSED: append to results; trip when there are at least min_calls results
        # TODO: and the failure share >= failure_rate. HALF_OPEN: a failure reopens at once;
        # TODO: trial_calls successes close. OPEN: ignore (a call that started earlier).
        raise NotImplementedError("record")

    async def call(self, fn):
        """await fn() through the breaker: CircuitOpen if refused; any exception from fn
        counts as a failure and propagates."""
        # TODO: Refuse with CircuitOpen(self.state) unless allow(). Await fn(); record(False)
        # TODO: and re-raise on any exception, else record(True) and return the result.
        raise NotImplementedError("call")


class Rejected(Exception):
    """The bulkhead is full: too many calls running and waiting."""


class Bulkhead:
    def __init__(self, max_concurrent, max_waiting=0):
        """Given."""
        self.max_concurrent = max_concurrent
        self.max_waiting = max_waiting
        self.running = 0
        self.waiting = 0
        self.sem = asyncio.Semaphore(max_concurrent)

    async def __aenter__(self):
        """Take a slot: at once if one is free, else wait if fewer than max_waiting are
        already waiting, else raise Rejected without waiting."""
        # TODO: self.sem.locked() is True when no slot is free. Count waiting around the
        # TODO: await (in a finally: the waiter may be cancelled), then running.
        raise NotImplementedError("__aenter__")

    async def __aexit__(self, *exc):
        """Give the slot back."""
        # TODO: Decrement running and release the semaphore.
        raise NotImplementedError("__aexit__")
