"""Lab 3.2: a chained hash table of Kconfig symbols (512 hlist buckets).
Reference solution."""
from enum import Enum

from hlist import HListHead, HListNode, hlist_add_head, hlist_del, hlist_iter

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

    def find(self, name):
        for s in hlist_iter(self.buckets[self.bucket_index(name)]):
            if s.name == name:
                return s
        return None

    def set(self, name, value):
        s = self.find(name)
        if s is not None:
            if s.value == value:
                return SetResult.UNCHANGED
            s.value = value  # in place: keeps its first-seen position
            return SetResult.REPLACED
        s = Sym(name, value)
        self.syms.append(s)
        hlist_add_head(s.node, self.buckets[self.bucket_index(name)])
        return SetResult.ADDED


def fnv1a(s):
    """32-bit FNV-1a over the UTF-8 bytes of s."""
    h = 2_166_136_261  # FNV offset basis
    for b in s.encode():
        h ^= b
        h = (h * 16_777_619) & U32  # FNV prime; keep 32 bits: the overflow is the point
    return h
