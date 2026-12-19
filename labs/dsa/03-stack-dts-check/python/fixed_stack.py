"""Lab 2.1, part 1: a stack with a fixed number of slots (no growing, like the C version)."""


class FixedStack:
    def __init__(self, n):
        self._items = [None] * n  # fixed storage: index it, never append to it
        self._top = 0  # number of items; _items[_top - 1] is the top

    def __len__(self):
        return self._top

    # TODO (Lab 2.1): three short methods on _items and _top.
    #
    # push(x): False if full (nothing changes), else store x and return True.
    # pop():   None if empty, else the top item; clear its slot.
    # peek():  None if empty, else the top item, left on the stack.

    def push(self, x):
        raise NotImplementedError("push")

    def pop(self):
        raise NotImplementedError("pop")

    def peek(self):
        raise NotImplementedError("peek")
