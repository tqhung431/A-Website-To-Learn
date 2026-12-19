"""Lab 6.2: decode raw addresses in a kernel oops with System.map and binary search."""
from symtab import Lookup  # noqa: F401  (you will need it)

# TODO (Lab 6.2). No bisect module: partition_point IS the one binary search.
#
# partition_point(n, pred): pred(i) is True for i < k and False for i >= k; return k with
#   O(log n) calls. Keep lo/hi with "pred true below lo, false at and above hi".
#   Python ints never overflow, but write mid as lo + (hi - lo) // 2 anyway: it is the
#   habit that matters in C, and the tests pass n close to 2**64.
# sym_cmp(a, b): -1, 0 or 1; by addr, then by name. (Sort with
#   t.sort(key=functools.cmp_to_key(sym_cmp)).)
# sym_lookup(t, addr) on a table sorted with sym_cmp:
#   ub = partition_point(len(t), lambda i: t[i].addr <= addr)   the first symbol PAST addr
#   None if ub == 0; otherwise the symbol is at address at = t[ub - 1].addr, but several
#   names may share it: take the FIRST one, with another partition_point (addr < at).
#   size = next larger address - at, or 0 if there is none.


def partition_point(n, pred):
    raise NotImplementedError("partition_point")


def sym_cmp(a, b):
    raise NotImplementedError("sym_cmp")


def sym_lookup(t, addr):
    raise NotImplementedError("sym_lookup")
