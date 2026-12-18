use crate::{tick_before, AddError, TimerId, TimerQueue};

impl TimerQueue {
    /// heap[i] = id and its idx = i: every move goes through here, so idx never goes stale.
    fn place(&mut self, i: usize, id: TimerId) {
        self.heap[i] = id;
        self.timers[id.0].idx = Some(i);
    }

    /// Move the timer at i up while it is earlier than its parent.
    fn sift_up(&mut self, mut i: usize) {
        let t = self.heap[i];
        while i > 0 {
            let parent = (i - 1) / 2;
            if !self.less(t, self.heap[parent]) {
                break;
            }
            self.place(i, self.heap[parent]); // the parent moves down: a "hole" moves up
            i = parent;
        }
        self.place(i, t);
    }

    /// Move the timer at i down while a child is earlier than it.
    fn sift_down(&mut self, mut i: usize) {
        let t = self.heap[i];
        let n = self.heap.len();
        loop {
            let mut c = 2 * i + 1; // left child
            if c >= n {
                break;
            }
            if c + 1 < n && self.less(self.heap[c + 1], self.heap[c]) {
                c += 1; // the earlier of the two children
            }
            if !self.less(self.heap[c], t) {
                break;
            }
            self.place(i, self.heap[c]);
            i = c;
        }
        self.place(i, t);
    }

    pub fn add(&mut self, id: TimerId, expires: u32) -> Result<(), AddError> {
        if self.timers[id.0].idx.is_some() {
            return Err(AddError::AlreadyQueued);
        }
        if self.heap.len() == self.cap {
            return Err(AddError::Full);
        }
        let t = &mut self.timers[id.0];
        t.expires = expires;
        t.seq = self.next_seq;
        self.next_seq = self.next_seq.wrapping_add(1);
        self.heap.push(id);
        let last = self.heap.len() - 1;
        self.place(last, id);
        self.sift_up(last);
        Ok(())
    }

    /// Take a queued timer out; false if it was not queued.
    pub fn cancel(&mut self, id: TimerId) -> bool {
        let Some(i) = self.timers[id.0].idx else {
            return false;
        };
        self.timers[id.0].idx = None;
        let last = self.heap.pop().expect("a queued timer means a non-empty heap");
        if last != id {
            // The last timer fills the hole. It may belong above or below it.
            self.place(i, last);
            if i > 0 && self.less(last, self.heap[(i - 1) / 2]) {
                self.sift_up(i);
            } else {
                self.sift_down(i);
            }
        }
        true
    }

    /// The earliest timer if it is due at `now` (expires == now counts), taken off the queue.
    pub fn pop_expired(&mut self, now: u32) -> Option<TimerId> {
        let id = self.peek()?;
        if tick_before(now, self.timers[id.0].expires) {
            return None;
        }
        self.cancel(id);
        Some(id)
    }
}
