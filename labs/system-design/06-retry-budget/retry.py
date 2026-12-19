"""Lab 3.1: retries that help instead of hurt.

A retry turns one failed request into two requests. When a server fails because it is
overloaded, retries add load exactly when it can least take it. Three tools keep
retries safe:
- exponential backoff with jitter: wait longer after each failure, at a random time,
  so clients do not retry in lockstep;
- a retry budget: retries may add at most `ratio` (say 10 %) on top of normal traffic,
  however many requests fail (Finagle, gRPC retry throttling, Envoy retry budgets);
- a cap on attempts, and retrying only errors that are worth retrying.
"""
import asyncio
import time

EPS = 1e-9


def backoff_delay(attempt, base, cap, rng, jitter="full"):
    """Seconds to wait before retry number `attempt` (1 for the first retry).

    The exponential ceiling is min(cap, base * 2 ** (attempt - 1)). jitter:
    "none": the ceiling; "full": uniform(0, ceiling); "equal": ceiling/2 + uniform(0, ceiling/2).
    """
    # TODO: ValueError for attempt < 1 or an unknown jitter. Use rng.uniform(a, b).
    raise NotImplementedError("backoff_delay")


class RetryBudget:
    """Retries may be at most `ratio` of requests, plus a small floor per second.

    A token bucket: every request deposits `ratio` tokens, time adds `per_second` tokens
    per second (so a quiet client can still retry), a retry spends one whole token. The
    balance never exceeds `max_tokens`.
    """

    def __init__(self, ratio=0.1, per_second=1.0, max_tokens=10.0, clock=time.monotonic):
        """Given."""
        self.ratio = ratio
        self.per_second = per_second
        self.max_tokens = max_tokens
        self.clock = clock
        self.tokens = max_tokens
        self.last = clock()

    def _refill(self):
        """Add per_second * elapsed tokens (capped), and move `last` to now."""
        # TODO: tokens = min(max_tokens, tokens + elapsed * per_second); last = now.
        raise NotImplementedError("_refill")

    def deposit(self):
        """Called once for every original request."""
        # TODO: refill first, then add ratio (capped).
        raise NotImplementedError("deposit")

    def try_withdraw(self):
        """Called before every retry: True (and one token spent) if the budget allows it."""
        # TODO: refill first. Ten deposits of 0.1 add up to 0.9999999999999999 in floating
        # TODO: point, so compare with a little slack: tokens >= 1 - EPS.
        raise NotImplementedError("try_withdraw")


class RetryPolicy:
    def __init__(self, max_attempts, base, cap, rng, jitter="full", budget=None):
        """Given. max_attempts counts the first try: 3 means at most 2 retries."""
        self.max_attempts = max_attempts
        self.base, self.cap, self.rng, self.jitter = base, cap, rng, jitter
        self.budget = budget

    def on_request(self):
        """Given: an original request is about to be sent."""
        if self.budget:
            self.budget.deposit()

    def next_delay(self, attempts_made):
        """After `attempts_made` failed attempts: the delay before the next one, or None.

        None when the attempts are used up, or when there is a budget and it refuses.
        Check the attempts first: a request that may not retry must not spend a token.
        """
        # TODO: the next retry is number attempts_made (1 after the first failure).
        raise NotImplementedError("next_delay")


RETRYABLE = (ConnectionError, TimeoutError)


async def retry_call(fn, policy, sleep=asyncio.sleep, retryable=RETRYABLE):
    """await fn(), retrying retryable errors as the policy allows.

    Calls policy.on_request() once. Any other exception, or a retryable one the policy
    will not retry, propagates as it is.
    """
    # TODO: count attempts; on a retryable error ask policy.next_delay(attempts):
    # TODO: None -> raise, else await sleep(delay) and try again.
    raise NotImplementedError("retry_call")
