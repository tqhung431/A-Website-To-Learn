//! Lab 3.1, reference solution.

use crate::RwLock;

impl RwLock {
    pub fn read_lock(&self) {
        let st = self.state.lock().unwrap();
        let mut st = self
            .readers_ok
            .wait_while(st, |s| s.writer || s.waiting_writers > 0)
            .unwrap();
        st.readers += 1;
    }

    pub fn read_unlock(&self) {
        let mut st = self.state.lock().unwrap();
        st.readers -= 1;
        if st.readers == 0 {
            self.writer_ok.notify_one();
        }
    }

    pub fn write_lock(&self) {
        let mut st = self.state.lock().unwrap();
        st.waiting_writers += 1;
        let mut st = self
            .writer_ok
            .wait_while(st, |s| s.writer || s.readers > 0)
            .unwrap();
        st.waiting_writers -= 1;
        st.writer = true;
    }

    pub fn write_unlock(&self) {
        let mut st = self.state.lock().unwrap();
        st.writer = false;
        if st.waiting_writers > 0 {
            self.writer_ok.notify_one();
        } else {
            self.readers_ok.notify_all();
        }
    }
}
