//! Lab 4.1: a timer queue on a binary min-heap: O(log n) add, cancel and pop.
//! You edit src/timer_queue.rs: `place`, `sift_up`, `sift_down`, `add`, `cancel`, `pop_expired`.
//!
//! The C version keeps pointers to timers that live in driver structs. Here the queue owns
//! a fixed set of timers and you refer to one by its `TimerId` (an index you can use for
//! your own per-timer data), and the heap is a Vec of ids that never grows past its capacity.

// The starter leaves given helpers unused until you write the TODOs.
#![cfg_attr(not(feature = "sol"), allow(dead_code))]

/// A timer of one queue: 0 .. the number of timers given to TimerQueue::new.
#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub struct TimerId(pub usize);

#[derive(Debug, Clone, Copy, Default)]
pub struct Timer {
    pub expires: u32,       // tick at which the timer fires; may wrap around 2^32
    pub seq: u32,           // set by add(): breaks ties, so equal deadlines fire in add order
    pub idx: Option<usize>, // position in the heap, None when not queued
}

/// a is before b on a tick counter that wraps: compare the difference as signed.
pub const fn tick_before(a: u32, b: u32) -> bool {
    (a.wrapping_sub(b) as i32) < 0
}

pub fn timer_less(a: &Timer, b: &Timer) -> bool {
    if a.expires != b.expires {
        tick_before(a.expires, b.expires)
    } else {
        tick_before(a.seq, b.seq)
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum AddError {
    AlreadyQueued,
    Full,
}

pub struct TimerQueue {
    timers: Vec<Timer>,
    heap: Vec<TimerId>, // heap[0] fires first; never longer than cap
    cap: usize,
    next_seq: u32,
}

impl TimerQueue {
    /// `ntimers` timers, at most `cap` of them queued at once. All memory is taken here.
    pub fn new(ntimers: usize, cap: usize) -> Self {
        TimerQueue { timers: vec![Timer::default(); ntimers], heap: Vec::with_capacity(cap), cap, next_seq: 0 }
    }

    pub fn timer(&self, id: TimerId) -> &Timer {
        &self.timers[id.0]
    }

    pub fn len(&self) -> usize {
        self.heap.len()
    }

    pub fn is_empty(&self) -> bool {
        self.heap.is_empty()
    }

    /// The earliest timer.
    pub fn peek(&self) -> Option<TimerId> {
        self.heap.first().copied()
    }

    /// Heap property and idx fields valid?
    pub fn check(&self) -> bool {
        self.heap.iter().enumerate().all(|(i, &id)| {
            self.timers[id.0].idx == Some(i)
                && (i == 0 || !timer_less(&self.timers[id.0], &self.timers[self.heap[(i - 1) / 2].0]))
        })
    }

    fn less(&self, a: TimerId, b: TimerId) -> bool {
        timer_less(&self.timers[a.0], &self.timers[b.0])
    }
}

#[cfg(not(feature = "sol"))]
#[allow(unused_variables, unused_imports, unused_mut, dead_code)]
mod timer_queue;
#[cfg(feature = "sol")]
#[path = "../solution/timer_queue.rs"]
mod timer_queue;
