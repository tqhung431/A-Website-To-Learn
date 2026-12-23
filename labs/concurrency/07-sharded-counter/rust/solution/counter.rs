//! Lab 7.1, reference solution.

use crate::{ShardedCounter, SHARDS};
use std::sync::atomic::{AtomicU64, Ordering::Relaxed};

#[derive(Default)]
#[repr(align(64))]
pub struct Shard {
    pub(crate) value: AtomicU64,
}

impl ShardedCounter {
    pub fn add(&self, hint: usize, n: u64) {
        self.shards[hint % SHARDS].value.fetch_add(n, Relaxed);
    }

    pub fn read(&self) -> u64 {
        self.shards.iter().map(|s| s.value.load(Relaxed)).sum()
    }
}
