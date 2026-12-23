//! Lab 2.1: a bounded blocking queue. You edit src/bq.rs: `push`, `pop` and `close`.
//!
//! `Condvar::wait` takes the MutexGuard and gives it back after waking, so you cannot wait
//! without holding the lock. What the compiler cannot check: that you wait in a loop, that
//! you notify the right condition variable, and that `close` wakes everyone.

// The starter does not read these fields yet; your code will.
#![cfg_attr(not(feature = "sol"), allow(dead_code))]

use std::collections::VecDeque;
use std::sync::{Condvar, Mutex};

struct State<T> {
    items: VecDeque<T>,
    closed: bool,
}

pub struct BlockingQueue<T> {
    state: Mutex<State<T>>,
    not_empty: Condvar, // wait here for "an item, or closed"
    not_full: Condvar,  // wait here for "a free slot, or closed"
    cap: usize,
}

impl<T> BlockingQueue<T> {
    /// Panics if `cap` is 0.
    pub fn new(cap: usize) -> Self {
        assert!(cap > 0, "BlockingQueue: capacity must be at least 1");
        BlockingQueue {
            state: Mutex::new(State {
                items: VecDeque::with_capacity(cap),
                closed: false,
            }),
            not_empty: Condvar::new(),
            not_full: Condvar::new(),
            cap,
        }
    }

    /// Items stored right now.
    pub fn len(&self) -> usize {
        self.state.lock().unwrap().items.len()
    }

    pub fn is_empty(&self) -> bool {
        self.len() == 0
    }
}

#[cfg(not(feature = "sol"))]
#[allow(unused_variables, unused_imports, unused_mut, dead_code)]
mod bq;
#[cfg(feature = "sol")]
#[path = "../solution/bq.rs"]
mod bq;
