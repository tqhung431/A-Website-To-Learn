use crate::{tick_before, AddError, TimerId, TimerQueue};

// TODO (Lab 4.1). The heap is self.heap (a Vec of TimerId, heap[0] earliest); a timer's
// position is self.timers[id.0].idx. Compare two timers with self.less(a, b).
//
// place(i, id):  heap[i] = id AND timers[id].idx = Some(i). Make every move go through it.
// sift_up(i):    while the timer is earlier than its parent (i - 1) / 2, move the parent
//                down. Place the timer once at the end ("hole" technique).
// sift_down(i):  pick the earlier child (2i + 1 or 2i + 2), move it up while it is earlier.
// add:           AlreadyQueued if idx is Some; Full at self.cap; set expires and seq
//                (next_seq, wrapping), push, place, sift_up.
// cancel:        the LAST timer fills the hole at i. It may need to go UP (earlier than the
//                new parent) or DOWN. Set the cancelled timer's idx to None.
// pop_expired:   peek; None if not due (tick_before(now, expires)); otherwise cancel it.

impl TimerQueue {
    fn place(&mut self, i: usize, id: TimerId) {
        todo!("place")
    }

    fn sift_up(&mut self, i: usize) {
        todo!("sift_up")
    }

    fn sift_down(&mut self, i: usize) {
        todo!("sift_down")
    }

    pub fn add(&mut self, id: TimerId, expires: u32) -> Result<(), AddError> {
        todo!("add")
    }

    /// Take a queued timer out; false if it was not queued.
    pub fn cancel(&mut self, id: TimerId) -> bool {
        todo!("cancel")
    }

    /// The earliest timer if it is due at `now` (expires == now counts), taken off the queue.
    pub fn pop_expired(&mut self, now: u32) -> Option<TimerId> {
        todo!("pop_expired")
    }
}
