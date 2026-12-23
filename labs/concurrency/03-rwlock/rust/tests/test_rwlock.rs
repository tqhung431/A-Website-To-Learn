//! Tests for Lab 3.1 (Rust). `deadline` turns a thread that waits forever into a failure.

use conc_rwlock::RwLock;
use labtest::deadline;
use std::sync::atomic::{AtomicBool, AtomicU64, AtomicUsize, Ordering::SeqCst};
use std::sync::Barrier;
use std::thread;
use std::time::Duration;

const PAUSE: Duration = Duration::from_millis(100);

#[test]
fn one_thread_lock_and_unlock() {
    let rw = RwLock::new();
    rw.read_lock();
    assert_eq!(rw.snapshot(), (1, 0, false));
    rw.read_unlock();
    rw.write_lock();
    assert_eq!(rw.snapshot(), (0, 0, true));
    rw.write_unlock();
    assert_eq!(rw.snapshot(), (0, 0, false));
}

/// Four readers meet at a barrier while holding the lock: only possible if they share it.
#[test]
fn readers_share_the_lock() {
    deadline(30, || {
        let rw = RwLock::new();
        let inside = Barrier::new(4);
        thread::scope(|s| {
            for _ in 0..4 {
                s.spawn(|| {
                    rw.read_lock();
                    inside.wait();
                    rw.read_unlock();
                });
            }
        });
        assert_eq!(rw.snapshot(), (0, 0, false));
    });
}

#[test]
fn writer_waits_for_readers_and_readers_for_writer() {
    deadline(30, || {
        let rw = RwLock::new();
        let done = AtomicBool::new(false);
        rw.read_lock();
        thread::scope(|s| {
            s.spawn(|| {
                rw.write_lock();
                done.store(true, SeqCst);
                rw.write_unlock();
            });
            thread::sleep(PAUSE);
            assert!(!done.load(SeqCst), "a writer got in next to a reader");
            rw.read_unlock();
        });
        assert!(done.load(SeqCst));

        done.store(false, SeqCst);
        rw.write_lock();
        thread::scope(|s| {
            s.spawn(|| {
                rw.read_lock();
                done.store(true, SeqCst);
                rw.read_unlock();
            });
            thread::sleep(PAUSE);
            assert!(!done.load(SeqCst), "a reader got in next to a writer");
            rw.write_unlock();
        });
        assert!(done.load(SeqCst));
    });
}

/// A reader holds the lock, a writer waits, then a NEW reader arrives: it must queue behind
/// the writer.
#[test]
fn waiting_writer_blocks_new_readers() {
    deadline(30, || {
        let rw = RwLock::new();
        let order = AtomicUsize::new(0);
        let (wdone, rdone) = (AtomicBool::new(false), AtomicBool::new(false));
        rw.read_lock();
        let (wt, rt) = thread::scope(|s| {
            let w = s.spawn(|| {
                rw.write_lock();
                let t = order.fetch_add(1, SeqCst);
                wdone.store(true, SeqCst);
                rw.write_unlock();
                t
            });
            thread::sleep(PAUSE);
            let r = s.spawn(|| {
                rw.read_lock();
                let t = order.fetch_add(1, SeqCst);
                rdone.store(true, SeqCst);
                rw.read_unlock();
                t
            });
            thread::sleep(PAUSE);
            assert!(
                !rdone.load(SeqCst),
                "a new reader slipped past a waiting writer"
            );
            assert!(!wdone.load(SeqCst));
            rw.read_unlock();
            (w.join().unwrap(), r.join().unwrap())
        });
        assert_eq!((wt, rt), (0, 1), "the writer must go first");
    });
}

#[test]
fn writer_unlock_wakes_every_waiting_reader() {
    deadline(30, || {
        let rw = RwLock::new();
        let inside = Barrier::new(3);
        rw.write_lock();
        thread::scope(|s| {
            for _ in 0..3 {
                s.spawn(|| {
                    rw.read_lock();
                    inside.wait();
                    rw.read_unlock();
                });
            }
            thread::sleep(PAUSE);
            rw.write_unlock();
        });
        assert_eq!(rw.snapshot(), (0, 0, false));
    });
}

/// A config table: two fields that must always agree. They are atomics only so that safe
/// Rust can share them; each store is separate, so without the lock a reader can see one
/// field updated and the other not.
#[test]
fn config_readers_never_see_half_an_update() {
    deadline(60, || {
        let rw = RwLock::new();
        let (version, checksum) = (AtomicU64::new(0), AtomicU64::new(7));
        let bad = thread::scope(|s| {
            let readers: Vec<_> = (0..6)
                .map(|_| {
                    s.spawn(|| {
                        let mut bad = 0;
                        for _ in 0..20_000 {
                            rw.read_lock();
                            let (v, c) = (version.load(SeqCst), checksum.load(SeqCst));
                            rw.read_unlock();
                            if c != v * 31 + 7 {
                                bad += 1;
                            }
                        }
                        bad
                    })
                })
                .collect();
            for _ in 0..2 {
                s.spawn(|| {
                    for _ in 0..2000 {
                        rw.write_lock();
                        let v = version.load(SeqCst) + 1;
                        version.store(v, SeqCst);
                        checksum.store(v * 31 + 7, SeqCst);
                        rw.write_unlock();
                    }
                });
            }
            readers.into_iter().map(|h| h.join().unwrap()).sum::<u64>()
        });
        assert_eq!(bad, 0, "{bad} reads saw half an update");
        assert_eq!(version.load(SeqCst), 4000);
    });
}
