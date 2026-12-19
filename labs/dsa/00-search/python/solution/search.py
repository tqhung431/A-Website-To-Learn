"""Lab 0.1: linear search (given) and binary search, reference solution."""


def linear_search(a, key):
    """Index of key in the list a, or None. O(n)."""
    for i, x in enumerate(a):
        if x == key:
            return i
    return None


def binary_search(a, key):
    """Index of key in the SORTED list a, or None. O(log n)."""
    lo, hi = 0, len(a)  # half-open: key, if present, is in a[lo:hi]
    while lo < hi:
        mid = (lo + hi) // 2  # Python ints never overflow; in C write lo + (hi - lo) / 2
        if a[mid] < key:
            lo = mid + 1
        elif a[mid] > key:
            hi = mid
        else:
            return mid
    return None
