//! Lab 3.1: you write the four functions.

use crate::RwLock;

impl RwLock {
    /// Shared lock: wait while a writer holds the lock OR a writer is waiting.
    pub fn read_lock(&self) {
        // TODO: let st = self.state.lock().unwrap();
        //       let mut st = self.readers_ok
        //           .wait_while(st, |s| s.writer || s.waiting_writers > 0).unwrap();
        //       st.readers += 1;
        todo!("read_lock")
    }

    pub fn read_unlock(&self) {
        // TODO: readers -= 1 under the mutex; if it reached 0, self.writer_ok.notify_one().
        todo!("read_unlock")
    }

    /// Exclusive lock: wait while a writer or any reader holds the lock.
    pub fn write_lock(&self) {
        // TODO: waiting_writers += 1; wait_while (writer || readers > 0) on writer_ok;
        //       waiting_writers -= 1; writer = true.
        todo!("write_lock")
    }

    pub fn write_unlock(&self) {
        // TODO: writer = false; if a writer is waiting, writer_ok.notify_one(),
        //       else readers_ok.notify_all() (every waiting reader may go together).
        todo!("write_unlock")
    }
}
