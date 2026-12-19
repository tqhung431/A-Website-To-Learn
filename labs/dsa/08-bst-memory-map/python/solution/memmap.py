"""Lab 4.2: a memory map of non-overlapping address ranges in a binary search tree with
parent links (the shape of the kernel's rbtree, without the balancing). Reference solution.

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

    @staticmethod
    def _leftmost(n):
        while n.left is not None:
            n = n.left
        return n

    def first(self):
        return None if self.root is None else self._leftmost(self.root)

    def next(self, n):
        if n.right is not None:
            return self._leftmost(n.right)
        while n.parent is not None:  # climb until we come up from a LEFT child
            if n.parent.right is not n:
                return n.parent
            n = n.parent
        return None

    def _transplant(self, u, v):
        """Replace subtree u by subtree v in u's parent (or as the root)."""
        p = u.parent
        if p is None:
            self.root = v
        elif p.left is u:
            p.left = v
        else:
            p.right = v
        if v is not None:
            v.parent = p

    def erase(self, z):
        if z.left is None:
            self._transplant(z, z.right)
        elif z.right is None:
            self._transplant(z, z.left)
        else:
            # Two children: the successor y takes z's place. Move the node, not its key.
            y = self._leftmost(z.right)
            if y.parent is not z:
                self._transplant(y, y.right)
                y.right = z.right
                y.right.parent = y
            self._transplant(z, y)
            y.left = z.left
            y.left.parent = y
        z.parent = z.left = z.right = None

    def insert(self, r):
        if r.size == 0 or r.last > U64_MAX:
            raise ValueError(f"bad region {r!r}")
        parent, go_left, cur = None, False, self.root
        while cur is not None:
            parent = cur
            if r.last < cur.base:
                go_left, cur = True, cur.left
            elif r.base > cur.last:
                go_left, cur = False, cur.right
            else:
                # Disjoint regions sorted by base: neither fully left nor fully right of
                # cur means it overlaps cur.
                raise OverlapError(cur)
        self._link_node(r, parent, go_left)

    def find(self, addr):
        n = self.root
        while n is not None:
            if addr < n.base:
                n = n.left
            elif addr > n.last:
                n = n.right
            else:
                return n
        return None
