//! Lab 8.2: a bitmap allocator for contiguous, aligned ranges. You edit src/bitmap.rs.
//!
//! Kernel equivalents: bitmap_set(), bitmap_clear(), find_next_bit(),
//! find_next_zero_bit() and bitmap_find_next_zero_area() in lib/bitmap.c and
//! lib/find_bit.c; CMA (mm/cma.c) keeps one bit per page this way.
//!
//! Bit n lives in map[n / BITS_PER_WORD], bit n % BITS_PER_WORD. Bits past size in the
//! last word may hold anything: never report them.

pub type Word = u64;
pub const BITS_PER_WORD: usize = Word::BITS as usize;

pub const fn words_for(nbits: usize) -> usize {
    nbits.div_ceil(BITS_PER_WORD)
}

pub fn test_bit(n: usize, map: &[Word]) -> bool {
    (map[n / BITS_PER_WORD] >> (n % BITS_PER_WORD)) & 1 != 0
}

/// A pool of nbits units (pages), 1 bit each, 1 = in use. Owns its map.
pub struct BitmapPool {
    map: Vec<Word>,
    nbits: usize,
}

impl BitmapPool {
    pub fn new(nbits: usize) -> Self {
        BitmapPool { map: vec![0; words_for(nbits)], nbits }
    }

    pub fn map(&self) -> &[Word] {
        &self.map
    }

    pub fn size(&self) -> usize {
        self.nbits
    }
}

#[cfg(not(feature = "sol"))]
#[allow(unused_variables, unused_imports, unused_mut, dead_code)]
mod bitmap;
#[cfg(feature = "sol")]
#[path = "../solution/bitmap.rs"]
mod bitmap;

pub use bitmap::{bitmap_clear, bitmap_set, find_next_bit, find_next_zero_area, find_next_zero_bit};
