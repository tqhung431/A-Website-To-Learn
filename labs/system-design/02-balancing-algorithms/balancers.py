"""Lab 1.1: four ways to choose a backend.

The first three pick a server index for each request from the list of in-flight
counts. HashRing maps a KEY (a user id, a cache key) to a node, so the same key keeps
going to the same node, and only a small share of keys move when nodes come and go.
"""
import bisect  # noqa: F401  (sorted list operations for the ring)
import hashlib


class RoundRobin:
    def __init__(self, n):
        self.n = n
        self.next = 0

    def pick(self, outstanding):
        """0, 1, ..., n-1, 0, 1, ...: ignores the load."""
        # TODO: return self.next and advance it modulo n.
        raise NotImplementedError("RoundRobin.pick")


class LeastOutstanding:
    def __init__(self, n):
        self.n = n

    def pick(self, outstanding):
        """The server with the fewest in-flight requests; ties go to the lowest index."""
        # TODO
        raise NotImplementedError("LeastOutstanding.pick")


class PowerOfTwo:
    def __init__(self, n, rng):
        self.n = n
        self.rng = rng  # a random.Random: tests and simulations seed it

    def pick(self, outstanding):
        """Two DIFFERENT servers at random; the less loaded one (the first on a tie)."""
        # TODO: n == 1 has only one choice. Otherwise self.rng.sample(range(self.n), 2)
        # gives two distinct indices.
        raise NotImplementedError("PowerOfTwo.pick")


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
        # TODO: for i in range(self.vnodes): insert h64(f"{node}#{i}") into self.points
        # keeping it sorted (bisect.insort) and record its owner.
        raise NotImplementedError("HashRing.add")

    def remove(self, node):
        """Take node's virtual nodes off the ring. KeyError if it is not there."""
        # TODO: the reverse of add (bisect_left finds each point).
        raise NotImplementedError("HashRing.remove")

    def node_for(self, key):
        """The node of the first virtual node clockwise from h64(key), wrapping past the top.

        LookupError on an empty ring.
        """
        # TODO: bisect_right(self.points, h64(key)), modulo len(self.points).
        raise NotImplementedError("HashRing.node_for")
