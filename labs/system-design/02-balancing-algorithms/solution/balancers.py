"""Lab 1.1: four ways to choose a backend.

The first three pick a server index for each request from the list of in-flight
counts. HashRing maps a KEY (a user id, a cache key) to a node, so the same key keeps
going to the same node, and only a small share of keys move when nodes come and go.
"""
import bisect
import hashlib


class RoundRobin:
    def __init__(self, n):
        self.n = n
        self.next = 0

    def pick(self, outstanding):
        """0, 1, ..., n-1, 0, 1, ...: ignores the load."""
        i = self.next
        self.next = (self.next + 1) % self.n
        return i


class LeastOutstanding:
    def __init__(self, n):
        self.n = n

    def pick(self, outstanding):
        """The server with the fewest in-flight requests; ties go to the lowest index."""
        return min(range(self.n), key=outstanding.__getitem__)


class PowerOfTwo:
    def __init__(self, n, rng):
        self.n = n
        self.rng = rng  # a random.Random: tests and simulations seed it

    def pick(self, outstanding):
        """Two DIFFERENT servers at random; the less loaded one (the first on a tie)."""
        if self.n == 1:
            return 0
        a, b = self.rng.sample(range(self.n), 2)
        return b if outstanding[b] < outstanding[a] else a


def h64(text):
    """Given: a stable 64-bit hash (Python's hash() changes between runs)."""
    return int.from_bytes(hashlib.blake2b(text.encode(), digest_size=8).digest(), "big")


class HashRing:
    def __init__(self, nodes=(), vnodes=100):
        """Given: each node is placed on the ring `vnodes` times, at h64(f"{node}#{i}")."""
        self.vnodes = vnodes
        self.points = []  # sorted hashes of every virtual node
        self.owner = {}  # hash -> node
        for node in nodes:
            self.add(node)

    def nodes(self):
        return sorted(set(self.owner.values()))

    def add(self, node):
        """Place node's virtual nodes on the ring. ValueError if it is already there."""
        if node in self.owner.values():
            raise ValueError(f"{node} is already on the ring")
        for i in range(self.vnodes):
            point = h64(f"{node}#{i}")
            bisect.insort(self.points, point)
            self.owner[point] = node

    def remove(self, node):
        """Take node's virtual nodes off the ring. KeyError if it is not there."""
        if node not in self.owner.values():
            raise KeyError(node)
        for i in range(self.vnodes):
            point = h64(f"{node}#{i}")
            del self.points[bisect.bisect_left(self.points, point)]
            del self.owner[point]

    def node_for(self, key):
        """The node of the first virtual node clockwise from h64(key), wrapping past the top.

        LookupError on an empty ring.
        """
        if not self.points:
            raise LookupError("empty ring")
        i = bisect.bisect_right(self.points, h64(key))
        return self.owner[self.points[i % len(self.points)]]
