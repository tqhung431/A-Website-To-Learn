"""Lab 8.2: a bitmap allocator for contiguous, aligned ranges.
Reference solution.

Kernel equivalents: bitmap_set(), bitmap_clear(), find_next_bit(), find_next_zero_bit()
and bitmap_find_next_zero_area() in lib/bitmap.c and lib/find_bit.c; CMA (mm/cma.c)
keeps one bit per page this way.
"""
from words import BITS_PER_WORD, WORD_MASK, ctz64, words_for


def _first_mask(start):
    """Bits from start % 64 up to the top of the word."""
    return (WORD_MASK << (start % BITS_PER_WORD)) & WORD_MASK


def _last_mask(end):
    """Bits below end % 64; all ones if end is word-aligned."""
    return WORD_MASK >> (-end % BITS_PER_WORD)


def bitmap_set(bmap, start, length):
    if length == 0:
        return
    end, i, mask = start + length, start // BITS_PER_WORD, _first_mask(start)
    while i < (end - 1) // BITS_PER_WORD:  # whole words in the middle: one store each
        bmap[i] |= mask
        i, mask = i + 1, WORD_MASK
    bmap[i] |= mask & _last_mask(end)


def bitmap_clear(bmap, start, length):
    if length == 0:
        return
    end, i, mask = start + length, start // BITS_PER_WORD, _first_mask(start)
    while i < (end - 1) // BITS_PER_WORD:
        bmap[i] &= ~mask & WORD_MASK
        i, mask = i + 1, WORD_MASK
    bmap[i] &= ~(mask & _last_mask(end)) & WORD_MASK


def _find_next(bmap, size, start, invert):
    """One routine for both searches: invert = WORD_MASK turns "find zero" into "find one"."""
    if start >= size:
        return size
    i = start // BITS_PER_WORD
    w = (bmap[i] ^ invert) & _first_mask(start)
    while w == 0:
        i += 1
        if i >= words_for(size):
            return size
        w = bmap[i] ^ invert
    return min(i * BITS_PER_WORD + ctz64(w), size)  # the hit may be padding past size


def find_next_bit(bmap, size, start):
    return _find_next(bmap, size, start, 0)


def find_next_zero_bit(bmap, size, start):
    return _find_next(bmap, size, start, WORD_MASK)


def find_next_zero_area(bmap, size, start, nr, align_mask):
    while True:
        index = (find_next_zero_bit(bmap, size, start) + align_mask) & ~align_mask
        if index >= size or nr > size - index:
            return size
        end = index + nr
        busy = find_next_bit(bmap, end, index)
        if busy >= end:
            return index
        start = busy + 1  # every aligned start up to busy overlaps it


class BitmapPool:
    """A pool of nbits units (pages), 1 bit each, 1 = in use. Owns its map."""

    def __init__(self, nbits):
        self.map = [0] * words_for(nbits)
        self.size = nbits

    def alloc(self, nr, align_order):
        if nr == 0 or align_order >= BITS_PER_WORD:
            raise ValueError("BitmapPool.alloc: nr == 0 or alignment too large")
        start = find_next_zero_area(self.map, self.size, 0, nr, (1 << align_order) - 1)
        if start >= self.size:
            return None
        bitmap_set(self.map, start, nr)
        return start

    def free(self, start, nr):
        if nr <= 0 or start >= self.size or nr > self.size - start:
            return False
        # Freeing something that is not allocated is a bug in the caller: refuse it.
        if find_next_zero_bit(self.map, start + nr, start) < start + nr:
            return False
        bitmap_clear(self.map, start, nr)
        return True
