"""Lab 7.1: quorum reads and writes on N replicas.

Every key is stored on N nodes. A write is acknowledged once W nodes have it; a read asks R
nodes and returns the newest version among their answers. If R + W > N, every read quorum
overlaps every write quorum in at least one node, so a read sees the latest acknowledged
write. If R + W <= N, it may not.

Versions are (counter, writer): a writer first reads a quorum to learn the newest counter,
then writes counter + 1. Ties between writers are broken by the writer id, so all nodes
agree which version is newer. (This is the ABD register, Attiya, Bar-Noy and Dolev, 1995,
without its second read phase; Dynamo and Cassandra are relatives.)

A read that finds stale nodes among its replies writes the newest version back to them:
read repair.
"""
import random

NO_VERSION = (0, "")


class Unavailable(Exception):
    """Fewer nodes answered than the quorum needs."""


class Node:
    """Given: one replica. A node that is down answers nothing."""

    def __init__(self, name):
        self.name = name
        self.up = True
        self.data = {}  # key -> (version, value)

    def get(self, key):
        return self.data.get(key, (NO_VERSION, None))

    def put(self, key, version, value):
        """Keep the newer of what we have and what we are given."""
        if version > self.get(key)[0]:
            self.data[key] = (version, value)


class Cluster:
    """Given: N nodes and a network in which a write reaches W nodes at once and the other
    up nodes only `lag` seconds later (they are slower, or further away)."""

    def __init__(self, n=3, lag=0.5, seed=1):
        self.nodes = [Node(f"node-{i}") for i in range(n)]
        self.lag = lag
        self.rng = random.Random(seed)
        self.now = 0.0
        self.pending = []  # (deliver_at, node, key, version, value)

    def tick(self, now):
        self.now = now
        due = [p for p in self.pending if p[0] <= now]
        self.pending = [p for p in self.pending if p[0] > now]
        for _, node, key, version, value in due:
            if node.up:
                node.put(key, version, value)

    def fastest(self, k):
        """The first k up nodes to answer (in random order), or Unavailable."""
        up = [n for n in self.nodes if n.up]
        if len(up) < k:
            raise Unavailable(f"{len(up)} of {len(self.nodes)} nodes up, need {k}")
        self.rng.shuffle(up)
        return up[:k], up[k:]

    def later(self, node, key, version, value):
        self.pending.append((self.now + self.lag, node, key, version, value))


class QuorumClient:
    def __init__(self, cluster, r, w, writer="c1"):
        """Given."""
        self.cluster = cluster
        self.r = r
        self.w = w
        self.writer = writer
        self.repairs = 0

    def read(self, key, repair=True):
        """(version, value) of the newest answer among R nodes. With `repair`, put that
        version on every replying node that had an older one (count them in self.repairs)."""
        nodes, _ = self.cluster.fastest(self.r)
        replies = [(n, n.get(key)) for n in nodes]
        newest = max((got for _, got in replies), key=lambda vv: vv[0])
        if repair:
            for n, (version, _) in replies:
                if version < newest[0]:
                    n.put(key, *newest)
                    self.repairs += 1
        return newest

    def write(self, key, value):
        """Write a version newer than any a read quorum knows. Returns the version.
        Unavailable if fewer than W nodes are up (the read phase needs R)."""
        (counter, _), _ = self.read(key, repair=False)
        version = (counter + 1, self.writer)
        now, rest = self.cluster.fastest(self.w)
        for n in now:
            n.put(key, version, value)
        for n in rest:
            self.cluster.later(n, key, version, value)
        return version
