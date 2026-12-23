//! Lab 0.1: you write `hist_parallel`.

use crate::{hist_slice, BadThreads, Histogram, BINS, MAX_THREADS};
use std::thread;

/// Same result as `hist_serial`, with `threads` threads (1..=MAX_THREADS), one slice each.
pub fn hist_parallel(data: &[u8], threads: usize) -> Result<Histogram, BadThreads> {
    if threads == 0 || threads > MAX_THREADS {
        return Err(BadThreads);
    }
    // TODO:
    // 1. thread::scope(|s| { ... }) lets the threads borrow `data` (no Arc, no copy).
    // 2. For each i, spawn a thread that builds its own `[0u64; BINS]` over
    //    &data[hist_slice(data.len(), threads, i)] and RETURNS it.
    // 3. Collect the ScopedJoinHandles, join each one, and add its histogram into the result.
    todo!("hist_parallel")
}
