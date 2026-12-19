"""Given: N = 3 replicas; a client writes a key and another client reads it 0–1 s later,
while the slow replicas are 0.5 s behind. Then the same with nodes down."""
import random

from quorum import Cluster, QuorumClient, Unavailable


def stale_reads(r, w, trials=2000, seed=1):
    cluster = Cluster(n=3, lag=0.5, seed=seed)
    writer, reader = QuorumClient(cluster, r, w, "writer"), QuorumClient(cluster, r, w, "reader")
    rng = random.Random(seed)
    stale = 0
    t = 0.0
    for i in range(trials):
        t += 2.0
        cluster.tick(t)
        version = writer.write("k", i)
        cluster.tick(t + rng.uniform(0, 1))
        if reader.read("k")[0] < version:
            stale += 1
    return stale / trials, reader.repairs


def available(r, w, down):
    cluster = Cluster(n=3)
    for node in cluster.nodes[:down]:
        node.up = False
    client = QuorumClient(cluster, r, w)
    ok = []
    for op in (lambda: client.write("k", 1), lambda: client.read("k")):
        try:
            op()
            ok.append("yes")
        except Unavailable:
            ok.append("no")
    return ok


print("N=3   R W  R+W>N  stale reads  repairs   1 down: write read   2 down: write read")
for r, w in [(1, 1), (1, 2), (2, 1), (2, 2), (1, 3), (3, 1)]:
    stale, repairs = stale_reads(r, w)
    a1, a2 = available(r, w, 1), available(r, w, 2)
    print(f"      {r} {w}  {'yes' if r + w > 3 else 'no ':5s}  {100 * stale:9.1f} %  {repairs:7d}"
          f"            {a1[0]:3s}   {a1[1]:3s}           {a2[0]:3s}   {a2[1]:3s}")
