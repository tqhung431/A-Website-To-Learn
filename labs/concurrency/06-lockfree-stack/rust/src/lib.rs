//! Lab 6.1: a lock-free Treiber stack of node indices with a tagged head. You edit
//! src/lfstack.rs: `push` and `pop`.
//!
//! Head layout: the high 32 bits are a tag that grows on every change, the low 32 bits are
//! the top index + 1 (0 = empty). Working with indices into a pool the caller owns keeps
//! the lab in safe Rust: with real pointers, popping also needs a way to free nodes safely
//! (hazard pointers or epochs, as in the `crossbeam-epoch` crate).

use std::sync::atomic::{AtomicU32, AtomicU64};

pub const EMPTY: u32 = u32::MAX;

pub struct LockFreeStack {
    head: AtomicU64,
    next: Vec<AtomicU32>, // next[i]: the node under node i, or EMPTY
    hook: Option<fn()>,
}

pub fn pack(tag: u32, index: u32) -> u64 {
    (u64::from(tag) << 32) | u64::from(index.wrapping_add(1))
}
pub fn index_of(head: u64) -> u32 {
    (head as u32).wrapping_sub(1)
}
pub fn tag_of(head: u64) -> u32 {
    (head >> 32) as u32
}

impl LockFreeStack {
    /// An empty stack for nodes 0..n.
    pub fn new(n: u32) -> Self {
        Self::with_hook(n, None)
    }

    /// For the tests: `pop` calls `hook` once per attempt, after reading next, before its CAS.
    pub fn with_hook(n: u32, hook: Option<fn()>) -> Self {
        LockFreeStack {
            head: AtomicU64::new(pack(0, EMPTY)),
            next: (0..n).map(|_| AtomicU32::new(EMPTY)).collect(),
            hook,
        }
    }

    /// For the tests: an empty stack whose tag starts at `tag`, to reach the wrap-around
    /// without four billion pushes.
    pub fn with_tag(n: u32, tag: u32) -> Self {
        let s = Self::new(n);
        s.head.store(pack(tag, EMPTY), std::sync::atomic::Ordering::SeqCst);
        s
    }

    pub fn head(&self) -> u64 {
        self.head.load(std::sync::atomic::Ordering::SeqCst)
    }

    fn call_hook(&self) {
        if let Some(h) = self.hook {
            h();
        }
    }
}

#[cfg(not(feature = "sol"))]
#[allow(unused_variables, unused_imports, unused_mut, dead_code)]
mod lfstack;
#[cfg(feature = "sol")]
#[path = "../solution/lfstack.rs"]
mod lfstack;
