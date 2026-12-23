//! Lab 7.1: a sharded counter. You edit src/counter.rs: the `Shard` layout, `add` and `read`.

pub const CACHE_LINE: usize = 64;
pub const SHARDS: usize = 8;

pub use counter::Shard;

#[derive(Default)]
pub struct ShardedCounter {
    shards: [Shard; SHARDS],
}

impl ShardedCounter {
    pub fn new() -> Self {
        Self::default()
    }

    /// For the tests: one shard's value.
    pub fn shard(&self, i: usize) -> u64 {
        self.shards[i]
            .value
            .load(std::sync::atomic::Ordering::SeqCst)
    }
}

#[cfg(not(feature = "sol"))]
#[allow(unused_variables, unused_imports, unused_mut, dead_code)]
mod counter;
#[cfg(feature = "sol")]
#[path = "../solution/counter.rs"]
mod counter;
