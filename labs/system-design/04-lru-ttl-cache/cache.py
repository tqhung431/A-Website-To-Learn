"""Lab 2.1: an LRU cache with per-entry TTL, statistics and cache-aside loading.

Entries live in a dict (key -> node) and in a circular doubly linked list ordered from
most to least recently used, so get, put and eviction are all O(1). Expired entries are
removed lazily, when they are looked up (like Memcached and Redis's lazy expiry).
"""
import time

_MISSING = object()  # "no entry": None is a value you may cache


class _Node:
    __slots__ = ("expires", "key", "next", "prev", "value")

    def __init__(self, key=None, value=None, expires=None):
        self.key = key
        self.value = value
        self.expires = expires  # clock time after which the entry is gone; None: never
        self.prev = self.next = self


class LRUCache:
    def __init__(self, capacity, default_ttl=None, clock=time.monotonic):
        """Given."""
        if capacity < 1:
            raise ValueError("capacity must be >= 1")
        self.capacity = capacity
        self.default_ttl = default_ttl
        self.clock = clock
        self.map = {}
        self.head = _Node()  # sentinel: head.next is the most recent, head.prev the least
        self.stats = {"hits": 0, "misses": 0, "evicted": 0, "expired": 0}

    def __len__(self):
        return len(self.map)

    def keys(self):
        """Given: keys from most to least recently used (expired ones included)."""
        out, n = [], self.head.next
        while n is not self.head:
            out.append(n.key)
            n = n.next
        return out

    def hit_ratio(self):
        total = self.stats["hits"] + self.stats["misses"]
        return self.stats["hits"] / total if total else 0.0

    def _unlink(self, node):
        """Take node out of the list."""
        # TODO: two pointer updates: the neighbours point at each other.
        raise NotImplementedError("_unlink")

    def _push_front(self, node):
        """Insert node right after the sentinel (most recently used)."""
        # TODO: four pointer updates.
        raise NotImplementedError("_push_front")

    def _lookup(self, key):
        """The live node for key, moved to the front, or None. Counts hits, misses and
        expirations; an expired node is removed."""
        # TODO: not in the map: a miss. Expired (expires is not None and clock() >= expires):
        # TODO: remove it, count "expired" AND a miss. Otherwise move it to the front: a hit.
        raise NotImplementedError("_lookup")

    def get(self, key, default=None):
        """The cached value, or default on a miss."""
        node = self._lookup(key)
        return default if node is None else node.value

    def put(self, key, value, ttl=None):
        """Store value for ttl seconds (None: default_ttl; both None: no expiry).

        An existing key is updated and becomes the most recent. Over capacity, the least
        recently used entry is evicted.
        """
        # TODO: compute expires from ttl or default_ttl; update in place (and move to the
        # TODO: front) or insert a new node; then evict from self.head.prev while too big.
        raise NotImplementedError("put")

    def delete(self, key):
        """Remove key. True if it was there (expired or not)."""
        # TODO: pop it from the map and unlink it.
        raise NotImplementedError("delete")

    def get_or_load(self, key, loader, ttl=None, negative_ttl=None):
        """Cache-aside: the cached value, or loader(key), stored and returned.

        If loader raises, nothing is cached and the exception propagates. If it returns
        None (not found), None is cached only when negative_ttl is given, for that long.
        """
        # TODO: use _lookup (a cached None is a hit too), then loader, then put.
        raise NotImplementedError("get_or_load")


def jittered_ttl(base, spread, rng):
    """base scaled by a uniform random factor in [1 - spread, 1 + spread].

    Entries written together then expire spread out over time instead of all at once.
    """
    # TODO: rng.uniform(a, b). ValueError unless 0 <= spread < 1.
    raise NotImplementedError("jittered_ttl")
