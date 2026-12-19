"""Lab 3.1: a fixed-capacity hash map with open addressing (linear probing) and tombstones.
Reference solution.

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

    def _find(self, key):
        f = Found()
        i = self.hash(key, self.bits)
        for _ in range(self.cap):  # at most cap slots: ends even with no empty slot left
            s = self.slots[i]
            if s.state is State.EMPTY:
                f.empty = i
                return f
            if s.state is State.DELETED:
                if f.first_deleted is None:
                    f.first_deleted = i  # the key may still live past this tombstone
            elif s.key == key:
                f.at = i
                return f
            i = (i + 1) & (self.cap - 1)
        return f

    def put(self, key, value):
        """Insert or update. False if the key is new and the table is at its load limit."""
        f = self._find(key)
        if f.at is not None:
            self.slots[f.at].value = value
            return True
        if self.used == self.max_used:
            return False
        if f.first_deleted is not None:
            i = f.first_deleted
            self.deleted -= 1  # reuse a tombstone: shortens future searches
        else:
            i = f.empty
        s = self.slots[i]
        s.key, s.value, s.state = key, value, State.USED
        self.used += 1
        return True

    def get(self, key):
        at = self._find(key).at
        return None if at is None else self.slots[at].value

    def erase(self, key):
        at = self._find(key).at
        if at is None:
            return False
        self.slots[at].state = State.DELETED  # not EMPTY: keep later keys reachable
        self.used -= 1
        self.deleted += 1
        return True
