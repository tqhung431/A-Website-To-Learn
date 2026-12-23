//! Lab 8.1 (capstone): a sharded read-through cache with single-flight loads. You edit
//! src/cache.rs: `get`.
//!
//! The loader is any `Fn(u64) -> Option<i64> + Sync`: `None` means the load failed. It is
//! called with no lock held. See the C header for the three rules the tests check.

// The starter does not use the shards yet; your code will.
#![cfg_attr(not(feature = "sol"), allow(dead_code))]

use std::collections::HashMap;
use std::sync::{Condvar, Mutex};

pub const SHARDS: usize = 8;

enum Slot {
    Loading, // a thread is loading this key right now
    Ready(i64),
}

#[derive(Default)]
struct Shard {
    map: Mutex<HashMap<u64, Slot>>,
    loaded: Condvar, // notify_all when a load in this shard finishes or fails
}

pub struct Cache<F> {
    load: F,
    shards: Vec<Shard>,
}

impl<F: Fn(u64) -> Option<i64> + Sync> Cache<F> {
    pub fn new(load: F) -> Self {
        Cache {
            load,
            shards: (0..SHARDS).map(|_| Shard::default()).collect(),
        }
    }

    /// Entries, loading or ready (for the tests).
    pub fn len(&self) -> usize {
        self.shards
            .iter()
            .map(|s| s.map.lock().unwrap().len())
            .sum()
    }

    pub fn is_empty(&self) -> bool {
        self.len() == 0
    }
}

#[cfg(not(feature = "sol"))]
#[allow(unused_variables, unused_imports, unused_mut, dead_code)]
mod cache;
#[cfg(feature = "sol")]
#[path = "../solution/cache.rs"]
mod cache;
