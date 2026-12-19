"""Lab 8.2 (given): a bitmap as a list of 64-bit words.

Bit n lives in map[n // 64], bit n % 64. The list has exactly words_for(size) words, so
reading one word past the end raises IndexError. Bits past size in the last word may hold
anything: never report them. Python ints have no width: keep every word in 0 .. 2**64 - 1
with & WORD_MASK.
"""

BITS_PER_WORD = 64
WORD_MASK = (1 << 64) - 1


def words_for(nbits):
    return (nbits + BITS_PER_WORD - 1) // BITS_PER_WORD


def test_bit(n, bmap):
    return (bmap[n // BITS_PER_WORD] >> (n % BITS_PER_WORD)) & 1 == 1


def ctz64(w):
    """Index of the lowest set bit of a non-zero word (the kernel's __ffs)."""
    return (w & -w).bit_length() - 1
