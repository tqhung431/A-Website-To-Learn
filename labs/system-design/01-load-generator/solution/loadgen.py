"""Lab 0.2: closed-loop and open-loop load generators against a simulated server.

Time is an integer number of microseconds, so every result is exact and repeatable.
The server is a FIFO queue in front of `workers` identical workers; request i needs
service[i] microseconds of work once a worker picks it up.
"""
import heapq


def simulate(arrivals, service, workers=1):
    """Completion time of each request. arrivals must be sorted (FIFO order).

    Request i starts when it has arrived AND a worker is free, whichever is later; it
    takes the worker that frees up first.
    """
    if workers < 1 or len(arrivals) != len(service):
        raise ValueError("need workers >= 1 and one service time per arrival")
    free = [0] * workers  # min-heap: when each worker is next free
    done = []
    for at, work in zip(arrivals, service):
        start = max(at, heapq.heappop(free))
        heapq.heappush(free, start + work)
        done.append(start + work)
    return done


def closed_loop(service, clients=1, workers=1, think=0):
    """Each client sends a request, waits for the response, thinks, then sends the next.

    Returns one (sent, completed) pair per request, in the order they were sent. This
    is how a naive benchmark (a loop calling the server) behaves.
    """
    if clients < 1:
        raise ValueError("need clients >= 1")
    ready = [(0, c) for c in range(clients)]  # (time the client sends next, client)
    free = [0] * workers
    pairs = []
    for work in service:
        sent, client = heapq.heappop(ready)  # sends come out in time order: FIFO holds
        start = max(sent, heapq.heappop(free))
        heapq.heappush(free, start + work)
        pairs.append((sent, start + work))
        heapq.heappush(ready, (start + work + think, client))
    return pairs


def open_loop(service, interval, workers=1):
    """Request i is due at i * interval, whatever happened to earlier requests.

    Returns (intended start, completed) pairs: latency counts from when the request was
    SUPPOSED to be sent, so time spent waiting behind a stall is not hidden.
    """
    if interval <= 0:
        raise ValueError("need interval > 0")
    arrivals = [i * interval for i in range(len(service))]
    return list(zip(arrivals, simulate(arrivals, service, workers)))


def mean_in_flight(pairs):
    """Time-averaged number of requests in the system between the first start and last end.

    Sweep the starts (+1) and ends (-1) in time order and integrate the count over time.
    With Little's law this equals throughput * mean latency.
    """
    if not pairs:
        raise ValueError("no requests")
    events = sorted([(s, 1) for s, _ in pairs] + [(e, -1) for _, e in pairs])
    area = 0
    count = 0
    prev = events[0][0]
    for t, delta in events:
        area += count * (t - prev)
        count += delta
        prev = t
    return area / (events[-1][0] - events[0][0])
