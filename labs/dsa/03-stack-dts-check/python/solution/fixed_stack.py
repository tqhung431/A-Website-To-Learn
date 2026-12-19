"""Lab 2.1, part 1: a stack with a fixed number of slots. Reference solution."""


class FixedStack:
    def __init__(self, n):
        self._items = [None] * n
        self._top = 0

    def __len__(self):
        return self._top

    def push(self, x):
        if self._top == len(self._items):
            return False
        self._items[self._top] = x
        self._top += 1
        return True

    def pop(self):
        if self._top == 0:
            return None
        self._top -= 1
        x, self._items[self._top] = self._items[self._top], None
        return x

    def peek(self):
        return self._items[self._top - 1] if self._top else None
