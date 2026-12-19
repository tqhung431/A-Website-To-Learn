"""Given: a server with 4 workers and 40 ms of work per request (capacity 100 requests/s),
behind a queue, offered more than it can do. Clients give up after `client_timeout`.

  simulate(load=1.2, make_queue=FifoQueue, limit=None) -> dict

On the simulated clock (1 ms steps): Poisson arrivals at load * 100 per second; a request
refused by `limit` (an AIMDLimit, if given) or dropped by the queue gets an error at once;
a worker that frees up takes queue.get(). A request is *good* if its answer comes before
its client's timeout; an answer after that is *wasted* work.
"""
import random

from shedding import FifoQueue

WORKERS, SERVICE, CAPACITY = 4, 0.040, 100.0


class Clock:
    def __init__(self):
        self.now = 0.0

    def __call__(self):
        return self.now


def simulate(load=1.2, make_queue=FifoQueue, limit=None, seconds=60, client_timeout=1.0,
             seed=1, dt=0.001):
    # A request a queue drops would never call limit.finish(): use the limit with FifoQueue.
    assert limit is None or make_queue is FifoQueue, "AIMDLimit goes with FifoQueue"
    rng = random.Random(seed)
    clock = Clock()
    queue = make_queue(clock=clock)
    busy = []  # (done_at, arrived_at)
    good = wasted = offered = refused = 0
    latencies = []
    next_arrival = rng.expovariate(load * CAPACITY)
    for step in range(int(seconds / dt)):
        clock.now = step * dt
        while next_arrival <= clock.now:
            offered += 1
            if limit is None or limit.try_start():
                queue.put(next_arrival)
            else:
                refused += 1
            next_arrival += rng.expovariate(load * CAPACITY)
        still = []
        for done_at, arrived in busy:
            if done_at > clock.now:
                still.append((done_at, arrived))
                continue
            latency = done_at - arrived
            if latency <= client_timeout:
                good += 1
                latencies.append(latency)
            else:
                wasted += 1
            if limit is not None:
                limit.finish(latency, ok=latency <= client_timeout)
        busy = still
        while len(busy) < WORKERS:
            arrived = queue.get()
            if arrived is None:
                break
            busy.append((clock.now + rng.uniform(0.5, 1.5) * SERVICE, arrived))
    dropped = queue.dropped
    latencies.sort()
    pct = (lambda q: latencies[min(len(latencies) - 1, int(q * len(latencies)))]) if latencies \
        else (lambda q: 0.0)
    return {"offered": offered, "good": good, "wasted": wasted, "refused": refused,
            "dropped": dropped, "goodput": good / seconds, "p50": pct(0.5), "p99": pct(0.99),
            "queued": len(queue)}
