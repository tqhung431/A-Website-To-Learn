//! Lab 5.1: you write the spinlock and the seqlock. Use `std::hint::spin_loop()` while
//! spinning: it is the PAUSE / YIELD instruction of the C version.

use crate::{SeqPair, SpinLock};
use std::hint::spin_loop;
use std::sync::atomic::Ordering::{Acquire, Relaxed, Release};

impl SpinLock {
    /// True if this call took the lock.
    pub fn try_lock(&self) -> bool {
        // TODO: !self.locked.swap(true, Acquire)
        todo!("try_lock")
    }

    pub fn lock(&self) {
        // TODO: test-and-test-and-set: swap(true, Acquire); if it was already true,
        //       spin on load(Relaxed) with spin_loop() until false, then try again.
        todo!("lock")
    }

    pub fn unlock(&self) {
        // TODO: self.locked.store(false, Release)
        todo!("unlock")
    }
}

impl SeqPair {
    /// One writer at a time.
    pub fn write(&self, x: i64, y: i64) {
        // TODO: s = seq (Relaxed); seq = s + 1 (Relaxed); x, y stores (Release);
        //       seq = s + 2 (Release). Use wrapping_add: the counter may wrap.
        todo!("write")
    }

    /// A consistent (x, y), and how many times the read had to retry.
    pub fn read(&self) -> ((i64, i64), u32) {
        // TODO: loop: s1 = seq (Acquire); odd -> spin_loop(), retry; x, y (Acquire);
        //       s2 = seq (Relaxed); s1 == s2 -> return.
        todo!("read")
    }
}
