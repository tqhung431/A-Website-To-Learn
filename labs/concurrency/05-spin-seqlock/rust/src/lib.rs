//! Lab 5.1: a spinlock and a seqlock on atomics. You edit src/spinseq.rs.
//!
//! Both types here are "raw": `SpinLock` has lock/unlock but does not own data, and
//! `SeqPair` holds two `AtomicI64`. A real Rust spinlock would wrap `UnsafeCell<T>` and hand
//! out a guard (that needs `unsafe`); the lab keeps to safe Rust and focuses on the atomics
//! and their `Ordering`s, which are the same in every language.

// The starter does not read these fields yet; your code will.
#![cfg_attr(not(feature = "sol"), allow(dead_code))]

use std::sync::atomic::{AtomicBool, AtomicI64, AtomicU32};

#[derive(Default)]
pub struct SpinLock {
    locked: AtomicBool,
}

/// A seqlock protecting a pair of numbers. One writer at a time.
#[derive(Default)]
pub struct SeqPair {
    seq: AtomicU32, // even: stable; odd: a write is in progress
    x: AtomicI64,
    y: AtomicI64,
}

impl SpinLock {
    pub fn new() -> Self {
        Self::default()
    }
}

impl SeqPair {
    pub fn new() -> Self {
        Self::default()
    }

    /// For the tests.
    pub fn seq(&self) -> u32 {
        self.seq.load(std::sync::atomic::Ordering::SeqCst)
    }
}

#[cfg(not(feature = "sol"))]
#[allow(unused_variables, unused_imports, unused_mut, dead_code)]
mod spinseq;
#[cfg(feature = "sol")]
#[path = "../solution/spinseq.rs"]
mod spinseq;
