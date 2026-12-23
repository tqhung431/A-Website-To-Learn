//! Lab 6.1, reference solution.

use crate::{index_of, pack, tag_of, LockFreeStack, EMPTY};
use std::sync::atomic::Ordering::{Acquire, Relaxed, Release};

impl LockFreeStack {
    pub fn push(&self, idx: u32) {
        let mut old = self.head.load(Relaxed);
        loop {
            self.next[idx as usize].store(index_of(old), Relaxed);
            let new = pack(tag_of(old).wrapping_add(1), idx);
            match self.head.compare_exchange_weak(old, new, Release, Relaxed) {
                Ok(_) => return,
                Err(cur) => old = cur,
            }
        }
    }

    pub fn pop(&self) -> u32 {
        let mut old = self.head.load(Acquire);
        loop {
            let top = index_of(old);
            if top == EMPTY {
                return EMPTY;
            }
            let nxt = self.next[top as usize].load(Relaxed);
            self.call_hook();
            let new = pack(tag_of(old).wrapping_add(1), nxt);
            match self.head.compare_exchange_weak(old, new, Acquire, Acquire) {
                Ok(_) => return top,
                Err(cur) => old = cur,
            }
        }
    }
}
