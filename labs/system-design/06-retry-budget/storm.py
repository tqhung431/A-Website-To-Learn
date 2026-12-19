"""Given: a retry storm, simulated in 10 ms steps.

Clients send `rate` new requests per second. The server can serve `capacity(t)` per
second. Above that it is overloaded, and the extra requests are not free: each one still
costs WASTE of a real request's work (accepting it, parsing it, a query that times out),
so it completes capacity - WASTE * (offered - capacity) per second. Every failed
attempt asks the client's RetryPolicy for a delay; None means the request has failed.
"""
import heapq
import math

WASTE = 0.5


def simulate(make_policy, rate=1000, capacity=None, seconds=60, dt=0.01):
    """make_policy(clock) builds the clients' RetryPolicy; clock() is the simulated time.

    By default the server is down from t = 10 s to t = 15 s and serves 1200 requests/s
    otherwise. Returns per-second lists: new requests, attempts sent, successes, and
    requests that finally failed.
    """
    now = [0.0]
    policy = make_policy(lambda: now[0])
    capacity = capacity or (lambda t: 0 if 10 <= t < 15 else 1200)
    retries = []  # (time due, attempts already made)
    seq = 0
    acc = 0.0
    per_sec = {"new": [0] * seconds, "attempts": [0] * seconds, "ok": [0] * seconds, "failed": [0] * seconds}
    steps = int(seconds / dt)
    served_acc = 0.0
    for step in range(steps):
        t = now[0] = step * dt
        sec = int(t)
        acc += rate * dt
        new = int(acc)
        acc -= new
        batch = [0] * new  # attempts made so far, per request
        for _ in range(new):
            policy.on_request()
        while retries and retries[0][0] <= t:
            batch.append(heapq.heappop(retries)[2])
        per_sec["new"][sec] += new
        per_sec["attempts"][sec] += len(batch)
        if not batch:
            continue
        cap = capacity(t) * dt
        offered = len(batch)
        can = cap if offered <= cap else max(0.0, cap - WASTE * (offered - cap))
        served_acc = min(served_acc + can, offered)  # spare capacity cannot be saved up
        n_ok = min(offered, int(served_acc))
        served_acc -= n_ok
        per_sec["ok"][sec] += n_ok
        for made in batch[n_ok:]:  # the rest failed this time
            made += 1
            delay = policy.next_delay(made)
            if delay is None:
                per_sec["failed"][sec] += 1
            else:
                seq += 1
                heapq.heappush(retries, (t + max(delay, dt), seq, made))
    return per_sec


def success_rate(per_sec, start, end):
    ok = sum(per_sec["ok"][start:end])
    done = ok + sum(per_sec["failed"][start:end])
    return ok / done if done else math.nan


def amplification(per_sec, start, end):
    return sum(per_sec["attempts"][start:end]) / sum(per_sec["new"][start:end])
