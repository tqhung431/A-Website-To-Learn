//! Helpers shared by the tests of the Rust concurrency labs. No external crates.

use std::sync::mpsc;
use std::thread;
use std::time::Duration;

/// xorshift64: a tiny deterministic pseudo-random generator, so every run sees the same data.
pub struct Rng(u64);

impl Rng {
    pub fn new(seed: u64) -> Self {
        Rng(seed.max(1))
    }

    pub fn next_u64(&mut self) -> u64 {
        self.0 ^= self.0 << 13;
        self.0 ^= self.0 >> 7;
        self.0 ^= self.0 << 17;
        self.0
    }

    /// Uniform-enough value in 0..n (n > 0).
    pub fn below(&mut self, n: u64) -> u64 {
        self.next_u64() % n
    }
}

/// Run `f` on its own thread and fail the test if it does not finish within `secs` seconds.
///
/// A deadlock does not panic: it just stops. The test thread waits on a channel with a
/// timeout instead of joining, so a hang becomes a clear failure. (The stuck thread is left
/// behind; the test binary exits when the other tests are done.) A panic inside `f` is
/// passed on, so a failed assert in `f` fails the test as usual.
#[track_caller]
pub fn deadline<F, T>(secs: u64, f: F) -> T
where
    F: FnOnce() -> T + Send + 'static,
    T: Send + 'static,
{
    let (tx, rx) = mpsc::channel();
    let handle = thread::spawn(move || {
        let out = f();
        let _ = tx.send(());
        out
    });
    match rx.recv_timeout(Duration::from_secs(secs)) {
        Ok(()) => match handle.join() {
            Ok(v) => v,
            Err(p) => std::panic::resume_unwind(p),
        },
        Err(mpsc::RecvTimeoutError::Disconnected) => match handle.join() {
            Ok(v) => v,
            Err(p) => std::panic::resume_unwind(p), // f panicked before sending
        },
        Err(mpsc::RecvTimeoutError::Timeout) => {
            panic!("did not finish in {secs} s: a deadlock, or a thread waiting forever?")
        }
    }
}
