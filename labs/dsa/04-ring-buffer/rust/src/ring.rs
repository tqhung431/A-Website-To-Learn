use std::sync::atomic::Ordering::{Acquire, Relaxed, Release};

use crate::{Consumer, Producer};

// TODO (Lab 2.2). self.ring gives you head, tail (AtomicU32), size, mask and the unsafe
// helpers copy_in / copy_out. The counters only grow: use wrapping_sub / wrapping_add.
//
// Memory order, as in the C version:
//   your own counter (producer: head, consumer: tail)   load(Relaxed)
//   the other side's counter                            load(Acquire)
//   your counter, after touching the buffer             store(.., Release)
//
// write/read copy min(len, space or count) bytes in at most two parts: from off = head & mask
// up to the end of the buffer, then the rest from slot 0. Update the counter ONCE at the end.
// Put a // SAFETY: comment on each unsafe block saying why the slots are free (or filled).

impl Producer<'_> {
    /// Add one byte; false if the ring is full.
    pub fn put(&mut self, b: u8) -> bool {
        todo!("put")
    }

    /// Add as many bytes of `src` as fit; returns how many.
    pub fn write(&mut self, src: &[u8]) -> usize {
        todo!("write")
    }
}

impl Consumer<'_> {
    /// Take one byte; None if the ring is empty.
    pub fn get(&mut self) -> Option<u8> {
        todo!("get")
    }

    /// Take up to `dst.len()` bytes; returns how many.
    pub fn read(&mut self, dst: &mut [u8]) -> usize {
        todo!("read")
    }
}
