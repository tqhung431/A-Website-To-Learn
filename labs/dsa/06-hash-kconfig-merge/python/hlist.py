"""Lab 3.2: the kernel's hlist, a singly linked bucket list with a one-pointer head.

An hlist_head is a single pointer, so a table of 512 buckets costs 512 pointers, not 1024.
Each node keeps `pprev`: the object whose `.next` points at this node, which is either
the previous node or the head. (The kernel's head field is called `first`; here it is
`next` too, so that "the pointer that points at me" is always `pprev.next`.) With it a
node unlinks itself in O(1) without walking the bucket, and the first node is not a
special case.
"""


class HListHead:
    __slots__ = ("next",)

    def __init__(self):
        self.next = None  # the first node, or None for an empty bucket


class HListNode:
    __slots__ = ("next", "pprev", "owner")

    def __init__(self, owner=None):
        self.owner = owner  # the object this node is embedded in (container_of)
        self.next = None
        self.pprev = None  # None while the node is on no list


def hlist_iter(h):
    """Given: the owners of the nodes in bucket h, front to back."""
    n = h.next
    while n is not None:
        nxt = n.next
        yield n.owner
        n = nxt


# TODO (Lab 3.2).
#
# hlist_add_head(n, h): n becomes the first node. Its next is the old first node (whose
#   pprev must now be n), and n.pprev is h.
# hlist_del(n): whoever points at n (n.pprev) now points at n.next; if there is a next
#   node, its pprev becomes n.pprev. Then n.next = n.pprev = None. No loop.


def hlist_add_head(n, h):
    raise NotImplementedError("hlist_add_head")


def hlist_del(n):
    raise NotImplementedError("hlist_del")
