//! Tests for Lab 5.1 (Rust).

use conc_spin_seqlock::{SeqPair, SpinLock};
use labtest::deadline;
use std::sync::atomic::{AtomicBool, AtomicU64, Ordering::Relaxed, Ordering::SeqCst};
use std::sync::Barrier;
use std::thread;
use std::time::Duration;

#[test]
fn trylock_in_one_thread() {
    let s = SpinLock::new();
    assert!(s.try_lock());
    assert!(!s.try_lock(), "try_lock succeeded on a held lock");
    s.unlock();
    assert!(s.try_lock());
    s.unlock();
    s.lock();
    assert!(!s.try_lock());
    s.unlock();
}

/// The counter is incremented with a separate load and store (not fetch_add): only the
/// spinlock keeps two threads from interleaving and losing updates.
#[test]
fn spinlock_protects_a_counter() {
    deadline(60, || {
        let s = SpinLock::new();
        let counter = AtomicU64::new(0);
        thread::scope(|sc| {
            for _ in 0..4 {
                sc.spawn(|| {
                    for _ in 0..50_000 {
                        s.lock();
                        counter.store(counter.load(Relaxed) + 1, Relaxed);
                        s.unlock();
                    }
                });
            }
        });
        assert_eq!(counter.load(SeqCst), 200_000);
    });
}

#[test]
fn lock_waits_while_held() {
    deadline(30, || {
        let s = SpinLock::new();
        let done = AtomicBool::new(false);
        s.lock();
        thread::scope(|sc| {
            sc.spawn(|| {
                s.lock();
                done.store(true, SeqCst);
                s.unlock();
            });
            thread::sleep(Duration::from_millis(100));
            assert!(
                !done.load(SeqCst),
                "lock() returned while the lock was held"
            );
            s.unlock();
        });
        assert!(done.load(SeqCst));
    });
}

#[test]
fn seqlock_in_one_thread() {
    let p = SeqPair::new();
    p.write(3, -3);
    assert_eq!(p.seq(), 2);
    assert_eq!(p.read(), ((3, -3), 0));
    p.write(4, -4);
    assert_eq!(p.seq(), 4);
}

#[test]
fn seqlock_readers_never_see_a_torn_pair() {
    deadline(60, || {
        let p = SeqPair::new();
        let writer_done = AtomicBool::new(false);
        let reading = AtomicU64::new(0); // readers that have done their first read
        let start = Barrier::new(4); // 3 readers + the writer start together
        let seen = thread::scope(|sc| {
            let readers: Vec<_> = (0..3)
                .map(|_| {
                    sc.spawn(|| {
                        start.wait();
                        let (mut reads, mut torn, mut backwards, mut last) = (0u64, 0u64, 0u64, 0);
                        while !writer_done.load(SeqCst) {
                            let ((x, y), _) = p.read();
                            if reads == 0 {
                                reading.fetch_add(1, SeqCst);
                            }
                            reads += 1;
                            torn += u64::from(x + y != 0);
                            backwards += u64::from(x < last);
                            last = x;
                        }
                        (reads, torn, backwards)
                    })
                })
                .collect();
            start.wait();
            // A slow machine may not have run the readers yet. Bounded, in case one panicked.
            let t0 = std::time::Instant::now();
            while reading.load(SeqCst) < 3 && t0.elapsed() < Duration::from_secs(5) {
                thread::yield_now();
            }
            for i in 1..=200_000 {
                p.write(i, -i);
            }
            writer_done.store(true, SeqCst);
            readers
                .into_iter()
                .map(|h| h.join().unwrap())
                .collect::<Vec<_>>()
        });
        let torn: u64 = seen.iter().map(|s| s.1).sum();
        let backwards: u64 = seen.iter().map(|s| s.2).sum();
        assert!(seen.iter().map(|s| s.0).sum::<u64>() > 0);
        assert_eq!(torn, 0, "{torn} reads saw a mixed pair");
        assert_eq!(backwards, 0, "a reader saw x go backwards");
        assert_eq!(p.seq(), 400_000);
        assert_eq!(p.read().0, (200_000, -200_000));
    });
}
