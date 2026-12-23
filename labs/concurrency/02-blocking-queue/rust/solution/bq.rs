//! Lab 2.1, reference solution.

use crate::BlockingQueue;

impl<T> BlockingQueue<T> {
    pub fn push(&self, item: T) -> Result<(), T> {
        let st = self.state.lock().unwrap();
        let mut st = self
            .not_full
            .wait_while(st, |s| s.items.len() == self.cap && !s.closed)
            .unwrap();
        if st.closed {
            return Err(item);
        }
        st.items.push_back(item);
        self.not_empty.notify_one();
        Ok(())
    }

    pub fn pop(&self) -> Option<T> {
        let st = self.state.lock().unwrap();
        let mut st = self
            .not_empty
            .wait_while(st, |s| s.items.is_empty() && !s.closed)
            .unwrap();
        let item = st.items.pop_front()?; // None: closed and drained
        self.not_full.notify_one();
        Some(item)
    }

    pub fn close(&self) {
        self.state.lock().unwrap().closed = true; // the guard drops at the end of this line
        self.not_empty.notify_all();
        self.not_full.notify_all();
    }
}
