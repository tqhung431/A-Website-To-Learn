"""Lab 6.1: insertion, merge and heap sort behind one qsort-style API.

Each sort reorders the list a IN PLACE and orders elements only through less(x, y)
(True if x must come before y), so the same code sorts numbers, strings or records by any
key. No sorted(), list.sort(), heapq or bisect: the point is to write them.
"""

# TODO (Lab 6.1).
#
# isort: for i in 1..n-1, move a[i] left while less(a[j], a[j - 1]) (swap neighbours, or
#   hold the element and shift the others right). Strictly less: equal elements never
#   pass each other, so the sort is stable.
# msort: bottom-up. Merge runs of width w = 1, 2, 4, ... from one list into the other,
#   swapping the roles of a and buf after each pass; if the result ends in buf, copy it
#   back into a. When merging, take from the RIGHT run only if strictly smaller (stable).
# hsort: build a MAX-heap (sift down i = n // 2 - 1 down to 0), then repeatedly swap the
#   root with the last element of the heap and sift the new root down in the smaller heap.


def isort(a, less):
    raise NotImplementedError("isort")


def msort(a, buf, less):
    """buf is a scratch list with at least len(a) slots; its contents do not matter."""
    raise NotImplementedError("msort")


def hsort(a, less):
    raise NotImplementedError("hsort")
