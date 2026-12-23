//! Tests for Lab 8.1 (Rust).

use conc_cache::{Cache, SHARDS};
use labtest::{deadline, Rng};
use std::sync::atomic::{AtomicBool, AtomicU32, Ordering::SeqCst};
use std::sync::Barrier;
use std::thread;
use std::time::Duration;

/// A fake database: counts calls per key and returns key * 10.
struct Db {
    calls: Vec<AtomicU32>,
    delay: Duration,
    meet: Option<Barrier>,
    fail_first: AtomicBool,
}

impl Db {
    fn new(delay_ms: u64) -> Self {
        Db {
            calls: (0..256).map(|_| AtomicU32::new(0)).collect(),
            delay: Duration::from_millis(delay_ms),
            meet: None,
            fail_first: AtomicBool::new(false),
        }
    }
    fn load(&self, key: u64) -> Option<i64> {
        self.calls[key as usize].fetch_add(1, SeqCst);
        if let Some(b) = &self.meet {
            b.wait();
        }
        thread::sleep(self.delay);
        if self.fail_first.swap(false, SeqCst) {
            return None;
        }
        Some(key as i64 * 10)
    }
    fn calls(&self, key: u64) -> u32 {
        self.calls[key as usize].load(SeqCst)
    }
    fn total(&self) -> u32 {
        self.calls.iter().map(|c| c.load(SeqCst)).sum()
    }
}

#[test]
fn second_get_is_served_from_the_cache() {
    let db = Db::new(0);
    let c = Cache::new(|k| db.load(k));
    assert_eq!(c.get(7), Some(70));
    assert_eq!(c.get(7), Some(70));
    assert_eq!(c.get(8), Some(80));
    assert_eq!(db.calls(7), 1, "the second get(7) called the loader again");
    assert_eq!(db.total(), 2);
    assert_eq!(c.len(), 2);
}

#[test]
fn sixteen_threads_one_load() {
    deadline(30, || {
        let db = Db::new(50);
        let c = Cache::new(|k| db.load(k));
        let start = Barrier::new(16);
        let ok: usize = thread::scope(|s| {
            let hs: Vec<_> = (0..16)
                .map(|_| {
                    s.spawn(|| {
                        start.wait();
                        c.get(42) == Some(420)
                    })
                })
                .collect();
            hs.into_iter().map(|h| usize::from(h.join().unwrap())).sum()
        });
        assert_eq!(ok, 16);
        assert_eq!(db.calls(42), 1, "single flight: one load for 16 callers");
    });
}

/// Four keys of the SAME shard; each load waits for the other three at a barrier. Loading
/// with the shard's lock held deadlocks, and the deadline fails the test.
#[test]
fn loads_of_one_shard_run_in_parallel() {
    deadline(30, || {
        let mut db = Db::new(0);
        db.meet = Some(Barrier::new(4));
        let c = Cache::new(|k| db.load(k));
        thread::scope(|s| {
            for i in 0..4u64 {
                let c = &c;
                s.spawn(move || {
                    let k = i * SHARDS as u64;
                    assert_eq!(c.get(k), Some(k as i64 * 10));
                });
            }
        });
        assert_eq!(db.total(), 4);
    });
}

#[test]
fn a_failed_load_is_retried() {
    deadline(30, || {
        let db = Db::new(50);
        db.fail_first.store(true, SeqCst);
        let c = Cache::new(|k| db.load(k));
        let start = Barrier::new(6);
        let got: Vec<Option<i64>> = thread::scope(|s| {
            let hs: Vec<_> = (0..6)
                .map(|_| {
                    s.spawn(|| {
                        start.wait();
                        c.get(5)
                    })
                })
                .collect();
            hs.into_iter().map(|h| h.join().unwrap()).collect()
        });
        assert_eq!(got.iter().filter(|v| v.is_none()).count(), 1);
        assert_eq!(got.iter().filter(|&&v| v == Some(50)).count(), 5);
        assert_eq!(db.calls(5), 2, "one failed load and one good one");
        assert_eq!(c.get(5), Some(50));
        assert_eq!(db.calls(5), 2);
    });
}

#[test]
fn stress_every_key_loaded_once() {
    deadline(60, || {
        let db = Db::new(0);
        let c = Cache::new(|k| db.load(k));
        let wrong: u32 = thread::scope(|s| {
            let hs: Vec<_> = (0..8u64)
                .map(|i| {
                    let c = &c;
                    s.spawn(move || {
                        let mut rng = Rng::new(1 + i * 7919);
                        let mut wrong = 0;
                        for _ in 0..20_000 {
                            let k = rng.below(200);
                            if c.get(k) != Some(k as i64 * 10) {
                                wrong += 1;
                            }
                        }
                        wrong
                    })
                })
                .collect();
            hs.into_iter().map(|h| h.join().unwrap()).sum()
        });
        assert_eq!(wrong, 0);
        let not_once = (0..200).filter(|&k| db.calls(k) != 1).count();
        assert_eq!(not_once, 0, "{not_once} keys were loaded more than once");
        assert_eq!(c.len(), 200);
    });
}
