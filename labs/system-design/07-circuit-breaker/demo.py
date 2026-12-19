"""Given: a dependency that goes down for 60 s, called 10 times a second for 3 minutes.

Without a breaker every call waits for the 2 s timeout. With one, calls fail in
microseconds while it is open, and a few trial calls notice when it is back.
"""
from breaker import CircuitBreaker


class Clock:
    now = 0.0


clock = Clock()


def run(with_breaker):
    b = CircuitBreaker(failure_rate=0.5, window=20, min_calls=10, open_for=10, trial_calls=3,
                       clock=lambda: clock.now)
    waited = tried = failed = rejected = 0
    for i in range(1800):
        clock.now = i / 10
        down = 30 <= clock.now < 90
        if with_breaker and not b.allow():
            rejected += 1  # fails fast, without calling
            continue
        tried += 1
        if down:
            waited += 2.0  # the call times out
            failed += 1
        if with_breaker:
            b.record(not down)
    return tried, failed, rejected, waited, b.transitions


for label, flag in (("no breaker", False), ("breaker", True)):
    tried, failed, rejected, waited, transitions = run(flag)
    print(f"{label:10}: {tried:4} calls tried, {failed:3} timed out, {rejected:3} refused at once, "
          f"{waited:5.0f} s spent waiting")
print("breaker states:", ", ".join(f"{s} at {t:.1f}s" for t, s in transitions))
