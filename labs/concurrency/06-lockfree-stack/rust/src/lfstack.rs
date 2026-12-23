//! Lab 6.1. The starter reads the head and then simply stores a new one (no CAS, no tag):
//! fine in one thread, broken in two. Rewrite both with `compare_exchange_weak` loops.

use crate::{index_of, pack, tag_of, LockFreeStack, EMPTY};
use std::sync::atomic::Ordering::{Acquire, Relaxed, Release};

impl LockFreeStack {
    /// Push node `idx`, which the caller owns.
    pub fn push(&self, idx: u32) {
        // TODO: let mut old = self.head.load(Relaxed);
        //       loop {
        //           self.next[idx as usize].store(index_of(old), Relaxed);
        //           match self.head.compare_exchange_weak(old, pack(tag_of(old).wrapping_add(1), idx),
        //                                                 Release, Relaxed) {
        //               Ok(_) => return,
        //               Err(cur) => old = cur,
        //           }
        //       }
        let old = self.head.load(Relaxed);
        self.next[idx as usize].store(index_of(old), Relaxed);
        self.head.store(pack(0, idx), Release);
    }

    /// Pop the top node, or EMPTY.
    pub fn pop(&self) -> u32 {
        // TODO: old = head (Acquire); loop { top = index_of(old); EMPTY -> return EMPTY;
        //       nxt = next[top] (Relaxed); self.call_hook();
        //       compare_exchange_weak(old, pack(tag + 1, nxt), Acquire, Acquire):
        //       Ok -> return top, Err(cur) -> old = cur }
        let old = self.head.load(Acquire);
        let top = index_of(old);
        if top == EMPTY {
            return EMPTY;
        }
        let nxt = self.next[top as usize].load(Relaxed);
        self.call_hook();
        self.head.store(pack(0, nxt), Release);
        top
    }
}
