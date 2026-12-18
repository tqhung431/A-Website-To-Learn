use crate::{words_for, BitmapPool, Word, BITS_PER_WORD};

/// Mask of the bits from position start % BITS_PER_WORD up to the top of the word.
fn first_word_mask(start: usize) -> Word {
    !0 << (start % BITS_PER_WORD)
}

/// Mask of the bits below position end % BITS_PER_WORD; all ones if end is word-aligned.
fn last_word_mask(end: usize) -> Word {
    !0 >> (end.wrapping_neg() % BITS_PER_WORD)
}

/// Set bits start .. start + len - 1.
pub fn bitmap_set(map: &mut [Word], start: usize, len: usize) {
    if len == 0 {
        return;
    }
    let end = start + len;
    let mut i = start / BITS_PER_WORD;
    let mut mask = first_word_mask(start);
    // Whole words in the middle are one store each, not BITS_PER_WORD of them.
    while i < (end - 1) / BITS_PER_WORD {
        map[i] |= mask;
        i += 1;
        mask = !0;
    }
    map[i] |= mask & last_word_mask(end);
}

/// Clear bits start .. start + len - 1.
pub fn bitmap_clear(map: &mut [Word], start: usize, len: usize) {
    if len == 0 {
        return;
    }
    let end = start + len;
    let mut i = start / BITS_PER_WORD;
    let mut mask = first_word_mask(start);
    while i < (end - 1) / BITS_PER_WORD {
        map[i] &= !mask;
        i += 1;
        mask = !0;
    }
    map[i] &= !(mask & last_word_mask(end));
}

/// One routine for both searches: invert = !0 turns "find zero" into "find one".
fn find_next(map: &[Word], size: usize, start: usize, invert: Word) -> usize {
    if start >= size {
        return size;
    }
    let mut i = start / BITS_PER_WORD;
    let mut w = (map[i] ^ invert) & first_word_mask(start);
    while w == 0 {
        i += 1;
        if i >= words_for(size) {
            return size;
        }
        w = map[i] ^ invert;
    }
    let hit = i * BITS_PER_WORD + w.trailing_zeros() as usize;
    hit.min(size) // the hit may be padding past size
}

/// Index of the first set bit >= start, or size if there is none.
pub fn find_next_bit(map: &[Word], size: usize, start: usize) -> usize {
    find_next(map, size, start, 0)
}

/// Index of the first clear bit >= start, or size if there is none.
pub fn find_next_zero_bit(map: &[Word], size: usize, start: usize) -> usize {
    find_next(map, size, start, !0)
}

/// Lowest index >= start where nr clear bits begin, with (index & align_mask) == 0, and
/// index + nr <= size. Returns size if there is none. align_mask is 2^k - 1.
pub fn find_next_zero_area(map: &[Word], size: usize, mut start: usize, nr: usize, align_mask: usize) -> usize {
    loop {
        let index = (find_next_zero_bit(map, size, start) + align_mask) & !align_mask;
        if index >= size || nr > size - index {
            return size; // not index + nr > size: no overflow
        }
        let end = index + nr;
        let busy = find_next_bit(map, end, index);
        if busy >= end {
            return index;
        }
        start = busy + 1; // every aligned start up to busy overlaps it
    }
}

impl BitmapPool {
    /// First fit of nr bits aligned to 2^align_order: the start index, or None if no
    /// such free range exists. Panics for nr == 0 or align_order >= BITS_PER_WORD
    /// (a caller bug, not a full pool).
    pub fn alloc(&mut self, nr: usize, align_order: u32) -> Option<usize> {
        assert!(nr != 0, "BitmapPool::alloc: nr == 0");
        assert!((align_order as usize) < BITS_PER_WORD, "BitmapPool::alloc: alignment too large");
        let start = find_next_zero_area(&self.map, self.nbits, 0, nr, (1 << align_order) - 1);
        if start >= self.nbits {
            return None;
        }
        bitmap_set(&mut self.map, start, nr);
        Some(start)
    }

    /// true, or false (nothing changed) if the range is empty, out of the pool, or not
    /// all in use.
    pub fn free(&mut self, start: usize, nr: usize) -> bool {
        if nr == 0 || start >= self.nbits || nr > self.nbits - start {
            return false;
        }
        // Freeing something that is not allocated is a bug in the caller: refuse it.
        if find_next_zero_bit(&self.map, start + nr, start) < start + nr {
            return false;
        }
        bitmap_clear(&mut self.map, start, nr);
        true
    }
}
