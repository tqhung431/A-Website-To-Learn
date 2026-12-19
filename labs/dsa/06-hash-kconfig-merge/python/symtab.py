"""Lab 3.2: a chained hash table of Kconfig symbols (512 hlist buckets)."""
from enum import Enum

from hlist import HListHead, HListNode, hlist_add_head, hlist_del, hlist_iter  # noqa: F401  (set() needs hlist_add_head)

SYMTAB_BITS = 9  # 512 buckets: about 2 symbols per bucket for a big defconfig
SYMTAB_SIZE = 1 << SYMTAB_BITS
U32 = 0xFFFF_FFFF


class SetResult(Enum):
    ADDED = 1
    REPLACED = 2
    UNCHANGED = 3


class Sym:
    def __init__(self, name, value):
        self.name = name
        self.value = value  # "y", "m", "n" (from "# ... is not set"), or a literal
        self.node = HListNode(self)  # embedded bucket link


class SymTab:
    def __init__(self):
        self.syms = []  # first-seen order; owns the symbols
        self.buckets = [HListHead() for _ in range(SYMTAB_SIZE)]

    def __len__(self):
        return len(self.syms)

    @staticmethod
    def bucket_index(name):
        # SYMTAB_SIZE is a power of two: keep the low bits. FNV-1a mixes well enough for that.
        return fnv1a(name) & (SYMTAB_SIZE - 1)

    def bucket(self, i):
        """Given: the symbols in bucket i."""
        return list(hlist_iter(self.buckets[i]))

    def stats(self):
        """Given: (longest bucket, number of empty buckets)."""
        sizes = [len(self.bucket(i)) for i in range(SYMTAB_SIZE)]
        return max(sizes), sizes.count(0)

    def remove(self, name):
        """Given: drop a symbol (a fragment can do that in a real merge tool)."""
        s = self.find(name)
        if s is None:
            return False
        hlist_del(s.node)
        self.syms.remove(s)
        return True

    def clear(self):
        for s in self.syms:
            hlist_del(s.node)
        self.syms = []

    # TODO (Lab 3.2).
    #
    # find(name): walk bucket_index(name) with hlist_iter; the Sym with that name, or None.
    # set(name, value): an existing Sym with the same value -> UNCHANGED; with another value
    #   -> replace it in place (it keeps its place in syms) -> REPLACED. A new name -> make a
    #   Sym, append it to syms, hlist_add_head its node into the bucket -> ADDED.

    def find(self, name):
        raise NotImplementedError("find")

    def set(self, name, value):
        raise NotImplementedError("set")


def fnv1a(s):
    """32-bit FNV-1a over the UTF-8 bytes of s.

    TODO (Lab 3.2): h = 2166136261; for each byte b: h ^= b, then h *= 16777619, keeping
    only 32 bits (h &= U32: in C the uint32_t does that by itself).
    """
    raise NotImplementedError("fnv1a")
