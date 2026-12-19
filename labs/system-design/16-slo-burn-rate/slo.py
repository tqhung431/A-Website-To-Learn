"""Lab 8.1: an SLO, its error budget, and multi-window burn-rate alerts.

SLO: 99.9 % of requests in a 30-day window succeed. The error budget is the other 0.1 %.
The *burn rate* is how fast the budget is being spent: error ratio / (1 - target). Burn rate
1 spends exactly the budget in 30 days; burn rate 14.4 spends 2 % of it in one hour.

Alert on burn rate over two windows at once (The Site Reliability Workbook, chapter 5):
the long window says "this has gone on long enough to matter", the short one says "and it
is still happening", so the alert stops soon after the problem does.

Counts are kept per minute as running (cumulative) totals in a ring, so the count over any
window is one subtraction: cum[now] - cum[now - k], whatever k is.
"""

# (severity, long window in minutes, short window in minutes, burn rate threshold)
ALERTS = [
    ("page", 60, 5, 14.4),         # 2 % of a 30-day budget in 1 hour
    ("page", 6 * 60, 30, 6.0),     # 5 % in 6 hours
    ("ticket", 3 * 1440, 6 * 60, 1.0),  # 10 % in 3 days
]


class MinuteCounter:
    """Requests and errors per minute, for the last `capacity` minutes.

    slots[m % (capacity + 1)] = (m, total requests up to the end of minute m, errors up to
    the end of minute m). Minutes only move forward; a minute with no add() has the same
    running totals as the minute before it.
    """

    def __init__(self, capacity=30 * 1440):
        """Given."""
        self.capacity = capacity
        self.slots = [None] * (capacity + 1)
        self.first = None  # first minute ever added
        self.last = None  # last minute added
        self.total = 0  # running totals up to the end of `last`
        self.errors = 0

    def add(self, minute, total, errors=0):
        """Count `total` requests, `errors` of them failed, in `minute` (an int)."""
        # TODO: First call: first = last = minute. A minute before `last`: ValueError.
        # TODO: A later minute: write (m, self.total, self.errors) into the slot of every minute
        # TODO: from last + 1 to minute - 1 (only the last `capacity` of them matter), last = minute.
        # TODO: Then add to the running totals and store (minute, total, errors) in its slot.
        raise NotImplementedError("add")

    def _at(self, minute):
        """Running (total, errors) at the end of `minute`."""
        # TODO: Before first: (0, 0). After last: the current running totals. Otherwise the
        # TODO: slot for `minute` (its stamp must equal minute; else it is older than capacity:
        # TODO: raise ValueError).
        raise NotImplementedError("_at")

    def window(self, now, minutes):
        """(requests, errors) in the `minutes` minutes ending with minute `now`."""
        # TODO: _at(now) - _at(now - minutes), element by element.
        raise NotImplementedError("window")


def burn_rate(requests, errors, target):
    """error ratio / error budget. 0 when there were no requests."""
    # TODO: 0.0 if requests == 0, else (errors / requests) / (1 - target).
    raise NotImplementedError("burn_rate")


class SLO:
    def __init__(self, target=0.999, period_minutes=30 * 1440, alerts=ALERTS):
        """Given."""
        self.target = target
        self.period = period_minutes
        self.alerts = alerts
        self.counter = MinuteCounter(period_minutes)

    def add(self, minute, total, errors=0):
        """Given."""
        self.counter.add(minute, total, errors)

    def budget_remaining(self, now):
        """Share of the error budget left over the last period: 1 - errors / allowed errors,
        where allowed = (1 - target) * requests in the period. 1.0 with no requests."""
        # TODO: requests, errors = window(now, period); allowed = (1 - target) * requests.
        raise NotImplementedError("budget_remaining")

    def firing(self, now):
        """The alerts (severity, long, short, threshold) whose burn rate is above the
        threshold over BOTH their windows at minute `now`."""
        # TODO: For each alert: burn_rate over window(now, long) and over window(now, short);
        # TODO: keep it when both are > threshold.
        raise NotImplementedError("firing")
