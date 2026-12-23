//! Lab 0.1, reference solution: every thread returns its own histogram; the caller adds
//! them up. `thread::scope` guarantees the threads end before `data` can go away.

use crate::{hist_slice, BadThreads, Histogram, BINS, MAX_THREADS};
use std::thread;

pub fn hist_parallel(data: &[u8], threads: usize) -> Result<Histogram, BadThreads> {
    if threads == 0 || threads > MAX_THREADS {
        return Err(BadThreads);
    }
    let h = thread::scope(|s| {
        let handles: Vec<_> = (0..threads)
            .map(|i| {
                let slice = &data[hist_slice(data.len(), threads, i)];
                s.spawn(move || {
                    let mut local = [0u64; BINS];
                    for &b in slice {
                        local[b as usize] += 1;
                    }
                    local // the result travels back through join(): nothing is shared
                })
            })
            .collect();
        let mut h = [0u64; BINS];
        for handle in handles {
            let local = handle.join().expect("a counting thread panicked");
            for (total, n) in h.iter_mut().zip(local) {
                *total += n;
            }
        }
        h
    });
    Ok(h)
}
