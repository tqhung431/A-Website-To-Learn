//! Lab 2.1: you write `push`, `pop` and `close`.

use crate::BlockingQueue;

impl<T> BlockingQueue<T> {
    /// Add `item` at the back, waiting while the queue is full. If the queue is (or becomes,
    /// while waiting) closed, the item comes back as `Err(item)`.
    pub fn push(&self, item: T) -> Result<(), T> {
        // TODO:
        //   let mut st = self.state.lock().unwrap();
        //   st = self.not_full.wait_while(st, |s| s.items.len() == self.cap && !s.closed).unwrap();
        //   (wait_while loops for you: it re-checks after every wake-up.)
        //   if closed: return Err(item). Else push_back, self.not_empty.notify_one(), Ok(()).
        todo!("push")
    }

    /// The front item, waiting while the queue is empty and open. `None` once the queue is
    /// closed AND empty.
    pub fn pop(&self) -> Option<T> {
        // TODO: the mirror image, waiting on not_empty; notify_one on not_full after taking.
        todo!("pop")
    }

    /// No more pushes. Wake every waiting thread; queued items can still be popped.
    pub fn close(&self) {
        // TODO: set closed under the lock, then notify_all() on BOTH condition variables.
        todo!("close")
    }
}
