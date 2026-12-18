//! Lab 2.2: a lock-free single-producer / single-consumer ring buffer.
//! You edit src/ring.rs: `Producer::put/write` and `Consumer::get/read`.
//!
//! In C, "only one producer and one consumer" is a comment. Here it is a type: `Ring::split`
//! borrows the ring mutably and hands out exactly one `Producer` and one `Consumer`. Neither
//! is `Clone`, so a second producer does not compile. Each can move to its own thread.
//!
//! The bytes live in `UnsafeCell`s because both threads touch the buffer through a shared
//! reference. The atomics `head` and `tail` decide who may touch which slot; `copy_in` and
//! `copy_out` (given) are the only `unsafe` code, and their callers must follow that rule.

// The starter leaves given helpers unused until you write the TODOs.
#![cfg_attr(not(feature = "sol"), allow(dead_code))]

use std::cell::UnsafeCell;
use std::sync::atomic::{AtomicU32, Ordering};

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct BadSize;

pub struct Ring {
    buf: Box<[UnsafeCell<u8>]>,
    size: u32,           // a power of two
    mask: u32,           // size - 1
    head: AtomicU32,     // next index to write: only the producer stores it
    tail: AtomicU32,     // next index to read: only the consumer stores it
}

// SAFETY: the buffer is shared between one Producer and one Consumer (enforced by `split`),
// and a slot is only written while it is free and only read while it is filled, which the
// head/tail protocol in ring.rs guarantees.
unsafe impl Sync for Ring {}

pub struct Producer<'a> {
    ring: &'a Ring,
}

pub struct Consumer<'a> {
    ring: &'a Ring,
}

impl Ring {
    /// A ring of `size` bytes: a power of two, at most 2^31.
    pub fn new(size: usize) -> Result<Ring, BadSize> {
        if !size.is_power_of_two() || size > 1 << 31 {
            return Err(BadSize);
        }
        Ok(Ring {
            buf: (0..size).map(|_| UnsafeCell::new(0)).collect(),
            size: size as u32,
            mask: size as u32 - 1,
            head: AtomicU32::new(0),
            tail: AtomicU32::new(0),
        })
    }

    /// Test hook: an empty ring whose counters start at `start` (to test wrap-around).
    pub fn reset_to(&mut self, start: u32) {
        *self.head.get_mut() = start;
        *self.tail.get_mut() = start;
    }

    /// The only producer and the only consumer, for as long as they live.
    pub fn split(&mut self) -> (Producer<'_>, Consumer<'_>) {
        (Producer { ring: self }, Consumer { ring: self })
    }

    pub fn mask(&self) -> u32 {
        self.mask
    }

    /// Bytes stored. Either side may call it, so both counters are read with Acquire.
    pub fn count(&self) -> u32 {
        let head = self.head.load(Ordering::Acquire);
        let tail = self.tail.load(Ordering::Acquire);
        head.wrapping_sub(tail) // modulo 2^32: correct even after the counters wrap
    }

    pub fn space(&self) -> u32 {
        self.size - self.count()
    }

    /// Copy `src` into the buffer from slot `off`. `off + src.len()` must not pass the end.
    ///
    /// # Safety
    /// Only the producer may call this, and only on slots that are free (not yet published
    /// to the consumer through `head`).
    unsafe fn copy_in(&self, off: u32, src: &[u8]) {
        let slots = &self.buf[off as usize..off as usize + src.len()];
        for (slot, &b) in slots.iter().zip(src) {
            *slot.get() = b;
        }
    }

    /// Copy from slot `off` into `dst`. `off + dst.len()` must not pass the end.
    ///
    /// # Safety
    /// Only the consumer may call this, and only on slots that are filled (published by the
    /// producer and not yet handed back through `tail`).
    unsafe fn copy_out(&self, off: u32, dst: &mut [u8]) {
        let slots = &self.buf[off as usize..off as usize + dst.len()];
        for (slot, b) in slots.iter().zip(dst) {
            *b = *slot.get();
        }
    }
}

impl Producer<'_> {
    pub fn space(&self) -> u32 {
        self.ring.space()
    }
}

impl Consumer<'_> {
    pub fn count(&self) -> u32 {
        self.ring.count()
    }
}

#[cfg(not(feature = "sol"))]
#[allow(unused_variables, unused_imports, unused_mut, dead_code)]
mod ring;
#[cfg(feature = "sol")]
#[path = "../solution/ring.rs"]
mod ring;
