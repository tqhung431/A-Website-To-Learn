//! Lab 0.1: count byte values with several threads. You edit src/hist.rs: `hist_parallel`.
//!
//! In C the racy version compiles and silently loses counts. In Rust it does not compile:
//! a closure that captures `&mut h` cannot be handed to two threads at once (E0499), and a
//! plain `&h` does not allow `h[v] += 1`. You must pick a correct design up front: here,
//! one private histogram per thread, added up after the threads finish.

pub const BINS: usize = 256;
pub const MAX_THREADS: usize = 64;
pub type Histogram = [u64; BINS];

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct BadThreads;

/// h[v] = how many bytes of `data` equal v. One thread.
pub fn hist_serial(data: &[u8]) -> Histogram {
    let mut h = [0; BINS];
    for &b in data {
        h[b as usize] += 1;
    }
    h
}

/// Byte range of slice `i` out of `k`, for `n` bytes. Sizes differ by at most one.
pub fn hist_slice(n: usize, k: usize, i: usize) -> std::ops::Range<usize> {
    let (base, extra) = (n / k, n % k);
    let first = i * base + i.min(extra);
    first..first + base + usize::from(i < extra)
}

#[cfg(not(feature = "sol"))]
#[allow(unused_variables, unused_imports, unused_mut, dead_code)]
mod hist;
#[cfg(feature = "sol")]
#[path = "../solution/hist.rs"]
mod hist;

pub use hist::hist_parallel;
