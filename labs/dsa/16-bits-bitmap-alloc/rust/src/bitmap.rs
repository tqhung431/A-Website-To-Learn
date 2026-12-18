use crate::{words_for, BitmapPool, Word, BITS_PER_WORD};

// TODO (Lab 8.2).
//
// bitmap_set / bitmap_clear: first word with a mask from start % BITS_PER_WORD upward,
//     whole words with !0, last word with a mask below end % BITS_PER_WORD.
//     Shifting a u64 by 64 panics in a debug build: think about end % 64 == 0.
// find_next_bit / find_next_zero_bit: look at a word at a time. For "zero", invert the
//     word. Mask off bits below start in the first word, skip words that are 0, then
//     w.trailing_zeros() (the kernel's __ffs) gives the bit. Never return a bit >= size,
//     and never index map[words_for(size)] (the slice is exactly that long: it panics).
// find_next_zero_area: first zero >= start, round up to the alignment; if a set bit sits
//     inside [index, index + nr), search again from just after it.
// BitmapPool::alloc: assert! nr != 0 and align_order < BITS_PER_WORD (a caller bug
//     panics, like an index out of bounds); None if there is no area.
// BitmapPool::free: false unless the whole range is inside the pool and in use.
//     Careful with start + nr: nr may be usize::MAX.

/// Set bits start .. start + len - 1.
pub fn bitmap_set(map: &mut [Word], start: usize, len: usize) {
    todo!()
}

/// Clear bits start .. start + len - 1.
pub fn bitmap_clear(map: &mut [Word], start: usize, len: usize) {
    todo!()
}

/// Index of the first set bit >= start, or size if there is none.
pub fn find_next_bit(map: &[Word], size: usize, start: usize) -> usize {
    todo!()
}

/// Index of the first clear bit >= start, or size if there is none.
pub fn find_next_zero_bit(map: &[Word], size: usize, start: usize) -> usize {
    todo!()
}

/// Lowest index >= start where nr clear bits begin, with (index & align_mask) == 0, and
/// index + nr <= size. Returns size if there is none. align_mask is 2^k - 1.
pub fn find_next_zero_area(map: &[Word], size: usize, start: usize, nr: usize, align_mask: usize) -> usize {
    todo!()
}

impl BitmapPool {
    /// First fit of nr bits aligned to 2^align_order: the start index, or None if no
    /// such free range exists. Panics for nr == 0 or align_order >= BITS_PER_WORD
    /// (a caller bug, not a full pool).
    pub fn alloc(&mut self, nr: usize, align_order: u32) -> Option<usize> {
        todo!()
    }

    /// true, or false (nothing changed) if the range is empty, out of the pool, or not
    /// all in use.
    pub fn free(&mut self, start: usize, nr: usize) -> bool {
        todo!()
    }
}
