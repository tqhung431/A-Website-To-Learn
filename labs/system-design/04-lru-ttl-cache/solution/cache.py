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
        node.prev.next = node.next
        node.next.prev = node.prev

    def _push_front(self, node):
        """Insert node right after the sentinel (most recently used)."""
        node.prev = self.head
        node.next = self.head.next
        self.head.next.prev = node
        self.head.next = node

    def _lookup(self, key):
        """The live node for key, moved to the front, or None. Counts hits, misses and
        expirations; an expired node is removed."""
        node = self.map.get(key)
        if node is None:
            self.stats["misses"] += 1
            return None
        if node.expires is not None and self.clock() >= node.expires:
            self._unlink(node)
            del self.map[key]
            self.stats["expired"] += 1
            self.stats["misses"] += 1
            return None
        self._unlink(node)
        self._push_front(node)
        self.stats["hits"] += 1
        return node

    def get(self, key, default=None):
        """The cached value, or default on a miss."""
        node = self._lookup(key)
        return default if node is None else node.value

    def put(self, key, value, ttl=None):
        """Store value for ttl seconds (None: default_ttl; both None: no expiry).

        An existing key is updated and becomes the most recent. Over capacity, the least
        recently used entry is evicted.
        """
        ttl = self.default_ttl if ttl is None else ttl
        expires = None if ttl is None else self.clock() + ttl
        node = self.map.get(key)
        if node is not None:
            node.value, node.expires = value, expires
            self._unlink(node)
        else:
            node = self.map[key] = _Node(key, value, expires)
        self._push_front(node)
        while len(self.map) > self.capacity:
            lru = self.head.prev
            self._unlink(lru)
            del self.map[lru.key]
            self.stats["evicted"] += 1

    def delete(self, key):
        """Remove key. True if it was there (expired or not)."""
        node = self.map.pop(key, None)
        if node is None:
            return False
        self._unlink(node)
        return True

    def get_or_load(self, key, loader, ttl=None, negative_ttl=None):
        """Cache-aside: the cached value, or loader(key), stored and returned.

        If loader raises, nothing is cached and the exception propagates. If it returns
        None (not found), None is cached only when negative_ttl is given, for that long.
        """
        node = self._lookup(key)
        if node is not None:
            return node.value
        value = loader(key)
        if value is not None:
            self.put(key, value, ttl)
        elif negative_ttl is not None:
            self.put(key, None, negative_ttl)
        return value


def jittered_ttl(base, spread, rng):
    """base scaled by a uniform random factor in [1 - spread, 1 + spread].

    Entries written together then expire spread out over time instead of all at once.
    """
    if not 0 <= spread < 1:
        raise ValueError("spread must be in [0, 1)")
    return base * rng.uniform(1 - spread, 1 + spread)
