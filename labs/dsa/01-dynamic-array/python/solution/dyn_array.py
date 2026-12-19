"""Lab 1.1: a growable array, written by hand. Reference solution.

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

    def reserve(self, cap):
        if cap <= self.capacity:
            return
        if cap > MAX_CAPACITY:
            raise OverflowError(f"capacity {cap} > {MAX_CAPACITY}")  # nothing changed
        self._grow_to(cap)

    def _make_room(self):
        if self._len == self.capacity:
            self.reserve(4 if self.capacity == 0 else 2 * self.capacity)

    def append(self, x):
        self._make_room()
        self._slots[self._len] = x
        self._len += 1

    def pop(self):
        if self._len == 0:
            raise IndexError("pop from empty DynArray")
        self._len -= 1
        x = self._slots[self._len]
        self._slots[self._len] = None  # drop the reference: no leak
        return x

    def insert(self, i, x):
        if not 0 <= i <= self._len:
            raise IndexError(i)
        self._make_room()
        for j in range(self._len, i, -1):  # from the end: nothing is overwritten
            self._slots[j] = self._slots[j - 1]
        self._slots[i] = x
        self._len += 1

    def remove(self, i):
        if not 0 <= i < self._len:
            raise IndexError(i)
        x = self._slots[i]
        for j in range(i, self._len - 1):
            self._slots[j] = self._slots[j + 1]
        self._len -= 1
        self._slots[self._len] = None
        return x
