//! Lab 4.1, reference solution.

use crate::{Shared, Stopped, ThreadPool};

pub(crate) fn worker(shared: &Shared) {
    loop {
        let st = shared.state.lock().unwrap();
        let mut st = shared
            .has_work
            .wait_while(st, |s| s.queue.is_empty() && !s.stopping)
            .unwrap();
        let Some(job) = st.queue.pop_front() else {
            return; // stopping, and nothing left to run
        };
        drop(st); // unlock: other workers keep going while this job runs
        job(); // FnOnce: the job and everything it captured are gone after this
        let mut st = shared.state.lock().unwrap();
        st.pending -= 1;
        if st.pending == 0 {
            shared.all_done.notify_all();
        }
    }
}

impl ThreadPool {
    pub fn execute<F: FnOnce() + Send + 'static>(&self, f: F) -> Result<(), Stopped> {
        let mut st = self.shared.state.lock().unwrap();
        if st.stopping {
            return Err(Stopped);
        }
        st.queue.push_back(Box::new(f));
        st.pending += 1;
        self.shared.has_work.notify_one();
        Ok(())
    }

    pub fn wait(&self) {
        let st = self.shared.state.lock().unwrap();
        let _st = self
            .shared
            .all_done
            .wait_while(st, |s| s.pending > 0)
            .unwrap();
    }
}

impl Drop for ThreadPool {
    fn drop(&mut self) {
        self.shared.state.lock().unwrap().stopping = true;
        self.shared.has_work.notify_all();
        for w in self.workers.drain(..) {
            w.join().unwrap();
        }
    }
}
