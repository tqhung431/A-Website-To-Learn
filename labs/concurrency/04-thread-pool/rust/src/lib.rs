//! Lab 4.1: a fixed-size thread pool. You edit src/pool.rs: `worker`, `execute`, `wait`
//! and `Drop`.
//!
//! Jobs are `Box<dyn FnOnce() + Send + 'static>`: `Send` because they move to another
//! thread, `'static` because the pool may outlive the caller's stack frame. To get a
//! result back, a job can send it through a channel (`std::sync::mpsc`).

// The starter does not use these yet; your code will.
#![cfg_attr(not(feature = "sol"), allow(dead_code))]

use std::collections::VecDeque;
use std::sync::{Arc, Condvar, Mutex};
use std::thread::JoinHandle;

type Job = Box<dyn FnOnce() + Send + 'static>;

#[derive(Default)]
struct State {
    queue: VecDeque<Job>,
    pending: usize, // jobs submitted and not finished: queued + running
    stopping: bool,
}

#[derive(Default)]
struct Shared {
    state: Mutex<State>,
    has_work: Condvar, // workers wait here: "a job, or stopping"
    all_done: Condvar, // wait() waits here: "pending == 0"
}

pub struct ThreadPool {
    shared: Arc<Shared>,
    workers: Vec<JoinHandle<()>>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct Stopped;

impl ThreadPool {
    /// Start `n` (1..=64) workers, each running `worker(shared)`. Panics on a bad `n`.
    pub fn new(n: usize) -> ThreadPool {
        assert!((1..=64).contains(&n), "ThreadPool: 1..=64 threads");
        let shared = Arc::new(Shared::default());
        let workers = (0..n)
            .map(|_| {
                let shared = Arc::clone(&shared);
                std::thread::spawn(move || pool::worker(&shared))
            })
            .collect();
        ThreadPool { shared, workers }
    }
}

#[cfg(not(feature = "sol"))]
#[allow(unused_variables, unused_imports, unused_mut, dead_code)]
mod pool;
#[cfg(feature = "sol")]
#[path = "../solution/pool.rs"]
mod pool;
