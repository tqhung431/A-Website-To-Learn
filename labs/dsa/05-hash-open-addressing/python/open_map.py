"""Lab 3.1: a fixed-capacity hash map with open addressing (linear probing) and tombstones.

The map does not allocate: it works inside a list of Slot objects the caller made once
(a static array on firmware). Keys and values are 32-bit unsigned integers.
"""
from dataclasses import dataclass
from enum import Enum

U32 = 0xFFFF_FFFF
GOLDEN_RATIO_32 = 0x61C8_8647  # 2**32 / phi, as in include/linux/hash.h


class State(Enum):
    EMPTY = 0
    USED = 1
    DELETED = 2  # a tombstone: the search goes on past it


@dataclass
class Slot:
    key: int = 0
    value: int = 0
    state: State = State.EMPTY


def hash_identity(key, bits):
    return key & ((1 << bits) - 1)


def hash_golden(key, bits):
    # Multiply, keep 32 bits (what a uint32_t does by itself), then take the HIGH bits:
    # they depend on every bit of the key.
    return ((key * GOLDEN_RATIO_32) & U32) >> (32 - bits)


@dataclass
class Found:
    """What one walk along the probe sequence of a key found (None: not seen)."""
    at: int | None = None  # the used slot holding the key
    first_deleted: int | None = None  # the first tombstone on the way
    empty: int | None = None  # the empty slot that ended the walk


class OpenMap:
    def __init__(self, slots, hash_fn):
        """A map over `slots` (cleared here): 4 .. 2**24 slots, a power of two."""
        n = len(slots)
        if not 4 <= n <= 1 << 24 or n & (n - 1):
            raise ValueError(f"{n} slots: need a power of two in 4 .. 2**24")
        for s in slots:
            s.key, s.value, s.state = 0, 0, State.EMPTY
        self.slots = slots
        self.cap = n
        self.bits = n.bit_length() - 1  # cap == 1 << bits
        self.used = 0
        self.deleted = 0
        self.max_used = n // 4 * 3  # load limit: 3/4 of cap
        self.hash = hash_fn

    def probes(self, key):
        """Given: the number of slots a lookup of key reads."""
        i, n = self.hash(key, self.bits), 0
        while n < self.cap:
            s = self.slots[i]
            n += 1
            if s.state is State.EMPTY or (s.state is State.USED and s.key == key):
                break
            i = (i + 1) & (self.cap - 1)
        return n

    # TODO (Lab 3.1).
    #
    # _find(key) -> Found: start at hash(key, bits) and step i = (i + 1) & (cap - 1).
    #   EMPTY ends the walk (record it); DELETED: remember the FIRST one and go on (the key
    #   may live past it); USED with this key: found. Look at most cap slots, so the walk
    #   ends even when no empty slot is left.
    # put(key, value) -> bool: update in place if found. Otherwise False at the load limit;
    #   else use the first tombstone (deleted -= 1) or the empty slot. used += 1.
    # get(key) -> value or None.
    # erase(key) -> bool: mark the slot DELETED, not EMPTY (later keys must stay reachable).

    def _find(self, key):
        raise NotImplementedError("_find")

    def put(self, key, value):
        raise NotImplementedError("put")

    def get(self, key):
        raise NotImplementedError("get")

    def erase(self, key):
        raise NotImplementedError("erase")
