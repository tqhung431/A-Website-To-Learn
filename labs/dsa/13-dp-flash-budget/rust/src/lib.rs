//! Lab 7.1: pick firmware features that fit in a flash budget and maximise their total
//! value: 0/1 knapsack with one dp row and a bit table to rebuild the choice.
//! You edit src/knapsack.rs.

#[derive(Debug, Clone, Default, PartialEq, Eq)]
pub struct Feature {
    pub name: String,
    pub kib: u32,   // flash cost
    pub value: u32, // benefit
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct KnapsackResult {
    pub value: u32,         // best total value
    pub chosen: Vec<bool>,  // one flag per feature: the subset that reaches it
}

/// rows x cols bits, all clear, packed 64 to a word (given).
pub struct BitTable {
    words: Vec<u64>,
    words_per_row: usize,
}

impl BitTable {
    pub fn new(rows: usize, cols: usize) -> Self {
        let words_per_row = cols.div_ceil(64);
        BitTable { words: vec![0; rows * words_per_row], words_per_row }
    }

    pub fn set(&mut self, r: usize, c: usize) {
        self.words[r * self.words_per_row + c / 64] |= 1 << (c % 64);
    }

    pub fn get(&self, r: usize, c: usize) -> bool {
        self.words[r * self.words_per_row + c / 64] >> (c % 64) & 1 == 1
    }

    pub fn bytes(&self) -> usize {
        self.words.len() * 8
    }
}

/// Lines "name kib value"; '#' starts a comment line.
pub fn parse_features(text: &str) -> Vec<Feature> {
    text.lines()
        .filter(|l| !l.starts_with('#'))
        .filter_map(|l| {
            let mut it = l.split_whitespace();
            Some(Feature { name: it.next()?.to_string(), kib: it.next()?.parse().ok()?, value: it.next()?.parse().ok()? })
        })
        .collect()
}

#[cfg(not(feature = "sol"))]
#[allow(unused_variables, unused_imports, unused_mut, dead_code)]
mod knapsack;
#[cfg(feature = "sol")]
#[path = "../solution/knapsack.rs"]
mod knapsack;

pub use knapsack::knapsack;
