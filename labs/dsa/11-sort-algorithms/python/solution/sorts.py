"""Lab 6.1: insertion, merge and heap sort behind one qsort-style API. Reference solution."""


def isort(a, less):
    for i in range(1, len(a)):
        x = a[i]
        j = i
        while j > 0 and less(x, a[j - 1]):  # strictly less: stable
            a[j] = a[j - 1]  # shift right, then drop x into the gap
            j -= 1
        a[j] = x


def msort(a, buf, less):
    n = len(a)
    src, dst = a, buf
    w = 1
    while w < n:
        for lo in range(0, n, 2 * w):
            mid, hi = min(lo + w, n), min(lo + 2 * w, n)
            i, j, k = lo, mid, lo
            while i < mid and j < hi:
                if less(src[j], src[i]):  # right only if strictly smaller: stable
                    dst[k] = src[j]
                    j += 1
                else:
                    dst[k] = src[i]
                    i += 1
                k += 1
            while i < mid:
                dst[k], i, k = src[i], i + 1, k + 1
            while j < hi:
                dst[k], j, k = src[j], j + 1, k + 1
        src, dst = dst, src
        w *= 2
    if src is not a:  # the sorted run ended in buf
        for k in range(n):
            a[k] = src[k]


def _sift_down(a, i, n, less):
    while True:
        c = 2 * i + 1
        if c >= n:
            return
        if c + 1 < n and less(a[c], a[c + 1]):
            c += 1  # the larger child
        if not less(a[i], a[c]):
            return
        a[i], a[c] = a[c], a[i]
        i = c


def hsort(a, less):
    n = len(a)
    for i in range(n // 2 - 1, -1, -1):  # build a max-heap, bottom up: O(n)
        _sift_down(a, i, n, less)
    for end in range(n - 1, 0, -1):
        a[0], a[end] = a[end], a[0]  # the largest goes to its final place
        _sift_down(a, 0, end, less)
