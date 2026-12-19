"""Lab 4.2: a memory map of non-overlapping address ranges in a binary search tree with
parent links (the shape of the kernel's rbtree, without the balancing).

Like the C version, the tree links (parent, left, right) live in each Region: the map does
not wrap regions in separate node objects. Addresses are 64-bit: 0 .. 2**64 - 1.
"""

U64_MAX = (1 << 64) - 1


class Region:
    def __init__(self, base, size, name=""):
        self.base, self.size, self.name = base, size, name
        self.parent = self.left = self.right = None  # tree links, all None when unlinked

    @property
    def last(self):
        """The last byte, inclusive (base + size would be 2**64 for a region at the top)."""
        return self.base + self.size - 1

    def __repr__(self):
        return f"Region({self.base:#x}, {self.size:#x}, {self.name!r})"


class OverlapError(ValueError):
    def __init__(self, other):
        super().__init__(f"overlaps {other!r}")
        self.other = other  # the region already in the map


class MemoryMap:
    def __init__(self):
        self.root = None

    def is_linked(self, r):
        return r is self.root or r.parent is not None

    def _link_node(self, r, parent, left):
        """Given, like rb_link_node: hook r as a new leaf under parent (None: as the root),
        on its left or right side."""
        r.parent, r.left, r.right = parent, None, None
        if parent is None:
            self.root = r
        elif left:
            parent.left = r
        else:
            parent.right = r

    def height(self):
        """Given: 0 for an empty tree."""
        def h(n):
            return 0 if n is None else 1 + max(h(n.left), h(n.right))
        return h(self.root)

    def check_links(self):
        """Given: the number of nodes, or None if a parent link is wrong (or there is a cycle)."""
        budget = [100_000]

        def check(n, parent):
            if n is None:
                return 0
            budget[0] -= 1
            if n.parent is not parent or budget[0] < 0:
                return None
            left, right = check(n.left, n), check(n.right, n)
            return None if left is None or right is None else 1 + left + right
        return check(self.root, None)

    # TODO (Lab 4.2). Five methods; none of them needs recursion.
    #
    # first():   the region with the lowest base: go left from the root. None if empty.
    # next(n):   in-order successor. A right subtree -> its leftmost node. Otherwise climb
    #            the parent links until you come up from a LEFT child; that parent is next.
    # erase(z):  CLRS delete with a helper _transplant(u, v) (v replaces u in u's parent,
    #            or as the root). Two children: the successor y (leftmost of z.right) takes
    #            z's place. Move the NODE, never copy base/size into z: callers hold
    #            references to regions. Finally z.parent = z.left = z.right = None.
    # insert(r): ValueError if size == 0 or r.last > U64_MAX. Walk down from the root:
    #            r.last < cur.base -> left, r.base > cur.last -> right, anything else
    #            overlaps cur -> raise OverlapError(cur). Then _link_node at the spot found.
    # find(addr): the region with base <= addr <= last, or None.

    def first(self):
        raise NotImplementedError("first")

    def next(self, n):
        raise NotImplementedError("next")

    def erase(self, z):
        raise NotImplementedError("erase")

    def insert(self, r):
        raise NotImplementedError("insert")

    def find(self, addr):
        raise NotImplementedError("find")
