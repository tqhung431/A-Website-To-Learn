"""Lab 0.1: linear search (given) and binary search (you write it)."""


def linear_search(a, key):
    """Index of key in the list a, or None. O(n)."""
    for i, x in enumerate(a):
        if x == key:
            return i
    return None


def binary_search(a, key):
    """Index of key in the SORTED list a, or None. O(log n).

    TODO (Lab 0.1): keep a half-open range [lo, hi) that must contain key if it is
    present. Look at mid = (lo + hi) // 2: too small -> lo = mid + 1, too big -> hi = mid.
    Stop when the range is empty. No bisect module, no a.index().
    """
    raise NotImplementedError("binary_search")
