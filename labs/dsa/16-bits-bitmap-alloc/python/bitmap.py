"""Lab 8.2: a bitmap allocator for contiguous, aligned ranges.

Kernel equivalents: bitmap_set(), bitmap_clear(), find_next_bit(), find_next_zero_bit()
and bitmap_find_next_zero_area() in lib/bitmap.c and lib/find_bit.c; CMA (mm/cma.c)
keeps one bit per page this way.
"""
from words import BITS_PER_WORD, WORD_MASK, ctz64, words_for  # noqa: F401  (you will need them)

# TODO (Lab 8.2). Work a WORD at a time, not a bit at a time.
#
# bitmap_set / bitmap_clear: first word with a mask from start % 64 upward, whole words
#     with WORD_MASK, last word with a mask below end % 64 (all ones if end % 64 == 0).
#     WORD_MASK << k grows past 64 bits in Python: & WORD_MASK it again.
# find_next_bit / find_next_zero_bit: for "zero", invert the word (w ^ WORD_MASK). Mask
#     off bits below start in the first word, skip words that are 0, then ctz64(w) gives
#     the bit. Never return a bit >= size, and never read map[words_for(size)].
# find_next_zero_area: first zero >= start, round up to the alignment
#     ((i + align_mask) & ~align_mask); if a set bit sits inside [index, index + nr),
#     search again from just after it.
# BitmapPool.alloc: ValueError for nr == 0 or align_order >= 64 (a caller bug); None if
#     there is no area; else set the bits and return the start.
# BitmapPool.free: False unless the whole range is inside the pool and in use.


def bitmap_set(bmap, start, length):
    """Set bits start .. start + length - 1."""
    raise NotImplementedError("bitmap_set")


def bitmap_clear(bmap, start, length):
    raise NotImplementedError("bitmap_clear")


def find_next_bit(bmap, size, start):
    """Index of the first set bit >= start, or size if there is none."""
    raise NotImplementedError("find_next_bit")


def find_next_zero_bit(bmap, size, start):
    raise NotImplementedError("find_next_zero_bit")


def find_next_zero_area(bmap, size, start, nr, align_mask):
    """Lowest index >= start where nr clear bits begin, with (index & align_mask) == 0 and
    index + nr <= size; size if there is none. align_mask is 2**k - 1."""
    raise NotImplementedError("find_next_zero_area")


class BitmapPool:
    """A pool of nbits units (pages), 1 bit each, 1 = in use. Owns its map."""

    def __init__(self, nbits):
        self.map = [0] * words_for(nbits)
        self.size = nbits

    def alloc(self, nr, align_order):
        """First fit of nr bits aligned to 2**align_order: the start index, or None."""
        raise NotImplementedError("alloc")

    def free(self, start, nr):
        raise NotImplementedError("free")
