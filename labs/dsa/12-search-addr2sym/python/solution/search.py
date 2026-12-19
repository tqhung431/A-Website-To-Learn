"""Lab 6.2: decode raw addresses with System.map and binary search. Reference solution."""
from symtab import Lookup


def partition_point(n, pred):
    lo, hi = 0, n  # invariant: pred true below lo, false at and above hi
    while lo < hi:
        mid = lo + (hi - lo) // 2  # (lo + hi) / 2 overflows in C for large n
        if pred(mid):
            lo = mid + 1
        else:
            hi = mid
    return lo


def sym_cmp(a, b):
    ka, kb = (a.addr, a.name), (b.addr, b.name)
    return (ka > kb) - (ka < kb)


def sym_lookup(t, addr):
    ub = partition_point(len(t), lambda i: t[i].addr <= addr)  # first symbol past addr
    if ub == 0:
        return None  # below the first symbol
    at = t[ub - 1].addr
    first = partition_point(ub, lambda i: t[i].addr < at)  # first alias at that address
    size = t[ub].addr - at if ub < len(t) else 0
    return Lookup(t[first], addr - at, size)
