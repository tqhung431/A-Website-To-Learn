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
        if self.state == OPEN:
            if self.clock() - self.opened_at < self.open_for:
                return False
            self._go(HALF_OPEN)
        if self.state == HALF_OPEN:
            if self.trials_started >= self.trial_calls:
                return False
            self.trials_started += 1
        return True

    def record(self, ok):
        """The outcome of a call that allow() let through."""
        if self.state == CLOSED:
            self.results.append(ok)
            n = len(self.results)
            if n >= self.min_calls and self.results.count(False) / n >= self.failure_rate:
                self._go(OPEN)
        elif self.state == HALF_OPEN:
            if not ok:
                self._go(OPEN)
            else:
                self.trials_ok += 1
                if self.trials_ok >= self.trial_calls:
                    self._go(CLOSED)

    async def call(self, fn):
        """await fn() through the breaker: CircuitOpen if refused; any exception from fn
        counts as a failure and propagates."""
        if not self.allow():
            raise CircuitOpen(self.state)
        try:
            result = await fn()
        except Exception:
            self.record(False)
            raise
        self.record(True)
        return result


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
        if self.sem.locked():
            if self.waiting >= self.max_waiting:
                raise Rejected(f"{self.running} running, {self.waiting} waiting")
            self.waiting += 1
            try:
                await self.sem.acquire()
            finally:
                self.waiting -= 1
        else:
            await self.sem.acquire()
        self.running += 1
        return self

    async def __aexit__(self, *exc):
        """Give the slot back."""
        self.running -= 1
        self.sem.release()
