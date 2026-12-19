"""Lab 1.2: a Linux-style circular doubly linked list.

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

    # TODO (Lab 1.2). Every operation is a few assignments, no loops:
    #
    # init():      an empty list points to itself both ways.
    # empty():     True if the list headed by self has no entries.
    # add(n):      insert node n right after self (at the front: a stack).
    # add_tail(n): insert node n right before self (at the back: a queue).
    #              Both are the same "insert between prev and next" with different
    #              neighbours: write a helper.
    # delete():    unlink self from whatever list it is on (its neighbours point at
    #              each other), then poison it: next = prev = None, so a use after
    #              delete fails loudly instead of corrupting the list.

    def init(self):
        raise NotImplementedError("init")

    def empty(self):
        raise NotImplementedError("empty")

    def add(self, n):
        raise NotImplementedError("add")

    def add_tail(self, n):
        raise NotImplementedError("add_tail")

    def delete(self):
        raise NotImplementedError("delete")
