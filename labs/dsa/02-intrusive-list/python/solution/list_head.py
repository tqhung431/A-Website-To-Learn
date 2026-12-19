"""Lab 1.2: a Linux-style circular doubly linked list. Reference solution.

Like the kernel's struct list_head, a ListHead is embedded in the object that sits on the
list (task.run = ListHead(task)), so one object can be on several lists at once and
moving it never allocates. `owner` plays the part of container_of(): from a node back to
the object it is embedded in. A list head is a ListHead too, linked to itself when empty.
"""


class ListHead:
    __slots__ = ("next", "prev", "owner")

    def __init__(self, owner=None):
        self.owner = owner  # the object this node is embedded in (None for a list head)
        self.next = None
        self.prev = None
        self.init()

    def __iter__(self):
        """Given: the owners of the entries, front to back. Safe against delete() of the
        entry just returned (like list_for_each_entry_safe): next is read first."""
        pos = self.next
        while pos is not self:
            nxt = pos.next
            yield pos.owner
            pos = nxt

    def init(self):
        self.next = self.prev = self

    def empty(self):
        return self.next is self

    @staticmethod
    def _insert(n, prev, nxt):
        """Link n between two neighbouring nodes: four writes."""
        nxt.prev = n
        n.next = nxt
        n.prev = prev
        prev.next = n

    def add(self, n):
        self._insert(n, self, self.next)

    def add_tail(self, n):
        self._insert(n, self.prev, self)

    def delete(self):
        self.prev.next = self.next
        self.next.prev = self.prev
        self.next = self.prev = None  # poison
