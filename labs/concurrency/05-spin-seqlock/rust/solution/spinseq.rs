//! Lab 5.1, reference solution.

use crate::{SeqPair, SpinLock};
use std::hint::spin_loop;
use std::sync::atomic::Ordering::{Acquire, Relaxed, Release};

impl SpinLock {
    pub fn try_lock(&self) -> bool {
        !self.locked.swap(true, Acquire)
    }

    pub fn lock(&self) {
        loop {
            if !self.locked.swap(true, Acquire) {
                return;
            }
            while self.locked.load(Relaxed) {
                spin_loop();
            }
        }
    }

    pub fn unlock(&self) {
        self.locked.store(false, Release);
    }
}

impl SeqPair {
    pub fn write(&self, x: i64, y: i64) {
        let s = self.seq.load(Relaxed);
        self.seq.store(s.wrapping_add(1), Relaxed);
        self.x.store(x, Release);
        self.y.store(y, Release);
        self.seq.store(s.wrapping_add(2), Release);
    }

    pub fn read(&self) -> ((i64, i64), u32) {
        let mut retries = 0;
        loop {
            let s1 = self.seq.load(Acquire);
            if s1 & 1 == 0 {
                let (x, y) = (self.x.load(Acquire), self.y.load(Acquire));
                if self.seq.load(Relaxed) == s1 {
                    return ((x, y), retries);
                }
            } else {
                spin_loop();
            }
            retries += 1;
        }
    }
}
