//! Lab 7.1. The starter adds to shard 0 with a separate load and store, and packs all the
//! shards into one cache line.

use crate::{ShardedCounter, SHARDS};
use std::sync::atomic::{AtomicU64, Ordering::Relaxed};

/// TODO: give every Shard its own 64-byte cache line: put #[repr(align(64))] on the struct
/// (Rust has no `alignas` on a field; aligning the struct also rounds its size up to 64).
#[derive(Default)]
pub struct Shard {
    pub(crate) value: AtomicU64,
}

impl ShardedCounter {
    /// Add n to shard (hint % SHARDS).
    pub fn add(&self, hint: usize, n: u64) {
        // TODO: self.shards[hint % SHARDS].value.fetch_add(n, Relaxed);
        let v = &self.shards[0].value;
        v.store(v.load(Relaxed) + n, Relaxed);
    }

    /// The sum of the shards.
    pub fn read(&self) -> u64 {
        // TODO: sum value.load(Relaxed) over every shard.
        self.shards[0].value.load(Relaxed)
    }
}
