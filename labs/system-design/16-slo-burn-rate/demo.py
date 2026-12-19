"""Given: 100 requests/s with a 0.02 % background error rate, then one incident after 30 quiet days.

For each incident: how soon a page or a ticket fires, how soon it stops after the incident
ends, and how much of the 30-day error budget the incident cost. For comparison, a naive
alert: "page when the 5-minute error ratio is above 0.1 %".
"""
import random

from slo import SLO, burn_rate

PER_MIN = 6000
START = 30 * 1440  # the incident starts after 30 quiet days: a full budget window

incidents = [
    ("outage, 100 % errors for 10 min", 1.0, 10),
    ("bad deploy, 5 % errors for 1 h", 0.05, 60),
    ("slow leak, 0.5 % errors for 2 days", 0.005, 2 * 1440),
    ("spike, 20 % errors for 2 min", 0.2, 2),
    ("blip, 2 % errors for 20 min", 0.02, 20),
]


def run(ratio, length, seed=1):
    rng = random.Random(seed)
    slo = SLO()
    first = {"page": None, "ticket": None, "naive": None}
    last_firing = {"page": None, "naive": None}
    budget_before = None
    for m in range(START + length + 1440):
        r = ratio if START <= m < START + length else 0.0002
        slo.add(m, PER_MIN, int(PER_MIN * r + rng.random()))
        if m == START - 1:
            budget_before = slo.budget_remaining(m)
        if m == START + length - 1:
            used = budget_before - slo.budget_remaining(m)
        if m < START:
            continue
        severities = {a[0] for a in slo.firing(m)}
        if burn_rate(*slo.counter.window(m, 5), slo.target) > 1:
            severities.add("naive")
        for s in severities:
            if first[s] is None:
                first[s] = m - START
            if s in last_firing:
                last_firing[s] = m - (START + length)
    return first, last_firing, used


def fmt(minutes):
    if minutes is None:
        return "-"
    return f"{minutes / 60:.1f} h" if abs(minutes) >= 120 else f"{minutes} min"


print(f"{'':36s} {'page after':>10s} {'stops':>8s} {'ticket':>8s} {'budget':>7s}"
      f" {'naive page':>11s} {'stops':>8s}")
for name, ratio, length in incidents:
    first, last, used = run(ratio, length)
    print(f"{name:36s} {fmt(first['page']):>10s} {fmt(last['page']):>8s} {fmt(first['ticket']):>8s}"
          f" {100 * used:6.1f}% {fmt(first['naive']):>11s} {fmt(last['naive']):>8s}")
print("\n'stops': the last minute the alert was firing, counted from the end of the incident.")
