"""Given: the server of sim.py (capacity 100 requests/s), clients that wait at most 1 s."""
from shedding import AIMDLimit, CoDelQueue, FifoQueue
from sim import simulate

print("load  policy           good/s  wasted  shed   p50     p99")
for load in (0.8, 1.2, 2.0):
    for name, kw in [("unbounded FIFO", {"make_queue": FifoQueue}),
                     ("CoDel queue", {"make_queue": CoDelQueue}),
                     ("AIMD limit", {"limit": AIMDLimit()})]:
        r = simulate(load=load, **kw)
        shed = r["dropped"] + r["refused"]
        print(f"{100 * load:3.0f}%  {name:15s}  {r['goodput']:6.1f}  {r['wasted']:6d}  {shed:5d}"
              f"  {1000 * r['p50']:4.0f} ms {1000 * r['p99']:4.0f} ms")
    print()
