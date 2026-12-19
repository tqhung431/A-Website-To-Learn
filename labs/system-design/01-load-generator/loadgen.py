"""Lab 0.2: closed-loop and open-loop load generators against a simulated server.

Time is an integer number of microseconds, so every result is exact and repeatable.
The server is a FIFO queue in front of `workers` identical workers; request i needs
service[i] microseconds of work once a worker picks it up.
"""
import heapq  # noqa: F401  (you will want a min-heap of "when is each worker free")


def simulate(arrivals, service, workers=1):
    """Completion time of each request. arrivals must be sorted (FIFO order).

    Request i starts when it has arrived AND a worker is free, whichever is later; it
    takes the worker that frees up first.
    """
    # TODO: ValueError if workers < 1 or the lists differ in length. Keep a min-heap with
    # one "free at" time per worker (all 0): pop the earliest, start = max(arrival, it),
    # push start + work back, and record start + work.
    raise NotImplementedError("simulate")


def closed_loop(service, clients=1, workers=1, think=0):
    """Each client sends a request, waits for the response, thinks, then sends the next.

    Returns one (sent, completed) pair per request, in the order they were sent. This
    is how a naive benchmark (a loop calling the server) behaves.
    """
    # TODO: ValueError if clients < 1. A second min-heap of (time the client sends next,
    # client), all at 0: pop the earliest client for each request in `service`, run the
    # request as in simulate(), and push the client back at completion + think.
    raise NotImplementedError("closed_loop")


def open_loop(service, interval, workers=1):
    """Request i is due at i * interval, whatever happened to earlier requests.

    Returns (intended start, completed) pairs: latency counts from when the request was
    SUPPOSED to be sent, so time spent waiting behind a stall is not hidden.
    """
    # TODO: ValueError if interval <= 0; otherwise this is simulate() with fixed arrivals.
    raise NotImplementedError("open_loop")


def mean_in_flight(pairs):
    """Time-averaged number of requests in the system between the first start and last end.

    Sweep the starts (+1) and ends (-1) in time order and integrate the count over time.
    With Little's law this equals throughput * mean latency.
    """
    # TODO: ValueError for no pairs. Sort the events; at each one add count * (t - prev)
    # to the area BEFORE applying its +1/-1. Divide by (last end - first start).
    raise NotImplementedError("mean_in_flight")
