//! Lab 3.1: a writer-preferring reader-writer lock from one `Mutex` and two `Condvar`s.
//! You edit src/rwlock.rs: `read_lock`, `read_unlock`, `write_lock`, `write_unlock`.
//!
//! The standard library already has `std::sync::RwLock<T>` (and it is what you should use
//! in real code). Writing one yourself shows what it does inside, and why "writers wait
//! for readers, readers wait for a WAITING writer" is a policy choice. This lock is "raw":
//! it does not own data; callers pair each lock with its unlock.

// The starter does not read these fields yet; your code will.
#![cfg_attr(not(feature = "sol"), allow(dead_code))]

use std::sync::{Condvar, Mutex};

#[derive(Default)]
struct State {
    readers: usize,         // readers holding the lock now
    waiting_writers: usize, // writers blocked in write_lock
    writer: bool,           // a writer holds the lock now
}

#[derive(Default)]
pub struct RwLock {
    state: Mutex<State>,
    readers_ok: Condvar, // readers wait here
    writer_ok: Condvar,  // writers wait here
}

impl RwLock {
    pub fn new() -> Self {
        Self::default()
    }

    /// For the tests: (readers, waiting_writers, writer) right now.
    pub fn snapshot(&self) -> (usize, usize, bool) {
        let s = self.state.lock().unwrap();
        (s.readers, s.waiting_writers, s.writer)
    }
}

#[cfg(not(feature = "sol"))]
#[allow(unused_variables, unused_imports, unused_mut, dead_code)]
mod rwlock;
#[cfg(feature = "sol")]
#[path = "../solution/rwlock.rs"]
mod rwlock;
