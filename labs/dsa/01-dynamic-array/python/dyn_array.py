"""Lab 1.1: a growable array, written by hand.

A Python list already grows by itself, so this lab does not use one as the array: the
storage is a FIXED-size list of slots made with [None] * capacity, and the only thing
you may do with it is read and write slots by index. No append, insert, pop, del or
slicing on self._slots: those would hide exactly the work this lab is about.
"""

MAX_CAPACITY = 1 << 32  # pretend the "machine" cannot hold more slots than this


class DynArray:
    def __init__(self):
        self._slots = []  # capacity == len(self._slots); slots past len are None
        self._len = 0
        self.reallocs = 0  # how many times the storage was (re)allocated

    def __len__(self):
        return self._len

    @property
    def capacity(self):
        return len(self._slots)

    def __getitem__(self, i):
        if not 0 <= i < self._len:
            raise IndexError(i)
        return self._slots[i]

    def _grow_to(self, cap):
        """Given: new storage of exactly cap slots, elements copied over one by one."""
        new = [None] * cap
        for i in range(self._len):
            new[i] = self._slots[i]
        self._slots = new
        self.reallocs += 1

    # TODO (Lab 1.1).
    #
    # reserve(cap): nothing to do if cap <= capacity. cap > MAX_CAPACITY -> raise
    #   OverflowError BEFORE touching anything. Otherwise _grow_to(cap).
    # append(x): when full, grow geometrically: capacity 0 -> 4, then double. Then store x.
    # pop(): IndexError if empty. Take the last element and set its slot back to None:
    #   a slot that still points at it would keep the object alive (a leak, in Python).
    # insert(i, x): 0 <= i <= len, else IndexError. Grow if full, move slots i..len-1
    #   one place right, starting FROM THE END, then store x at i.
    # remove(i): 0 <= i < len, else IndexError. Move i+1..len-1 one place left, clear the
    #   freed last slot, return the old element.

    def reserve(self, cap):
        raise NotImplementedError("reserve")

    def append(self, x):
        raise NotImplementedError("append")

    def pop(self):
        raise NotImplementedError("pop")

    def insert(self, i, x):
        raise NotImplementedError("insert")

    def remove(self, i):
        raise NotImplementedError("remove")
