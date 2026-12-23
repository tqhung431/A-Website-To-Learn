//! Lab 4.1: you write `worker`, `execute`, `wait` and `drop`.

use crate::{Shared, Stopped, ThreadPool};

/// The body of every worker thread.
pub(crate) fn worker(shared: &Shared) {
    // TODO: loop {
    //     let st = shared.state.lock().unwrap();
    //     let mut st = shared.has_work.wait_while(st, |s| s.queue.is_empty() && !s.stopping).unwrap();
    //     let Some(job) = st.queue.pop_front() else { return }; // stopping and drained
    //     drop(st);            // unlock BEFORE running the job
    //     job();
    //     lock again; pending -= 1; if it reached 0, shared.all_done.notify_all()
    // }
    todo!("worker")
}

impl ThreadPool {
    /// Queue `f`. Err(Stopped) once the pool is shutting down.
    pub fn execute<F: FnOnce() + Send + 'static>(&self, f: F) -> Result<(), Stopped> {
        // TODO: under the lock: if stopping, Err(Stopped); else push_back(Box::new(f)),
        //       pending += 1, has_work.notify_one(), Ok(()).
        todo!("execute")
    }

    /// Wait until every job submitted so far has finished.
    pub fn wait(&self) {
        // TODO: wait_while pending > 0 on all_done.
        todo!("wait")
    }
}

impl Drop for ThreadPool {
    fn drop(&mut self) {
        // TODO: set stopping under the lock, has_work.notify_all(), then join every
        // worker: for w in self.workers.drain(..) { w.join().unwrap(); }
        // Workers keep taking jobs until the queue is empty, so queued jobs still run.
        // (Empty in the starter: a panic inside drop while a test is already panicking
        // would abort every test.)
    }
}
