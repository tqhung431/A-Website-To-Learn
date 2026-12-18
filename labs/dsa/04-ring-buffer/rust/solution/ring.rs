use std::sync::atomic::Ordering::{Acquire, Relaxed, Release};

use crate::{Consumer, Producer};

impl Producer<'_> {
    /// Add one byte; false if the ring is full.
    pub fn put(&mut self, b: u8) -> bool {
        let r = self.ring;
        let head = r.head.load(Relaxed); // ours
        let tail = r.tail.load(Acquire); // theirs: the consumer is done with the slots it freed

        if head.wrapping_sub(tail) == r.size {
            return false;
        }
        // SAFETY: slot head is free: the ring is not full and only we write slots.
        unsafe { r.copy_in(head & r.mask, &[b]) };
        // Release: the byte above becomes visible before the new head does.
        r.head.store(head.wrapping_add(1), Release);
        true
    }

    /// Add as many bytes of `src` as fit; returns how many.
    pub fn write(&mut self, src: &[u8]) -> usize {
        let r = self.ring;
        let head = r.head.load(Relaxed);
        let tail = r.tail.load(Acquire);
        let off = head & r.mask;
        let n = src.len().min((r.size - head.wrapping_sub(tail)) as usize) as u32;
        let first = n.min(r.size - off); // bytes until the end of the buffer

        // SAFETY: the n slots from head are free; the two copies cover them exactly.
        unsafe {
            r.copy_in(off, &src[..first as usize]);
            r.copy_in(0, &src[first as usize..n as usize]); // wrapped part, may be empty
        }
        r.head.store(head.wrapping_add(n), Release); // one update for all n bytes
        n as usize
    }
}

impl Consumer<'_> {
    /// Take one byte; None if the ring is empty.
    pub fn get(&mut self) -> Option<u8> {
        let r = self.ring;
        let tail = r.tail.load(Relaxed); // ours
        let head = r.head.load(Acquire); // theirs: the bytes before head are written

        if head == tail {
            return None;
        }
        let mut b = [0u8];
        // SAFETY: slot tail is filled: head is past it, and only we free slots.
        unsafe { r.copy_out(tail & r.mask, &mut b) };
        // Release: we finished reading the slot before handing it back.
        r.tail.store(tail.wrapping_add(1), Release);
        Some(b[0])
    }

    /// Take up to `dst.len()` bytes; returns how many.
    pub fn read(&mut self, dst: &mut [u8]) -> usize {
        let r = self.ring;
        let tail = r.tail.load(Relaxed);
        let head = r.head.load(Acquire);
        let off = tail & r.mask;
        let n = dst.len().min(head.wrapping_sub(tail) as usize) as u32;
        let first = n.min(r.size - off);

        // SAFETY: the n slots from tail are filled; the two copies cover them exactly.
        unsafe {
            r.copy_out(off, &mut dst[..first as usize]);
            r.copy_out(0, &mut dst[first as usize..n as usize]);
        }
        r.tail.store(tail.wrapping_add(n), Release);
        n as usize
    }
}
