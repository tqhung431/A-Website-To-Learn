//! Tests for Lab 7.1 (Rust). Speed is not tested: run `make bench` (the C benchmark).

use conc_sharded_counter::{Shard, ShardedCounter, CACHE_LINE, SHARDS};
use labtest::deadline;
use std::mem::{align_of, size_of};
use std::sync::atomic::{AtomicBool, Ordering::SeqCst};
use std::thread;

#[test]
fn each_shard_has_its_own_cache_line() {
    assert_eq!(align_of::<Shard>(), CACHE_LINE, "align_of::<Shard>()");
    assert_eq!(size_of::<Shard>(), CACHE_LINE, "size_of::<Shard>()");
    assert_eq!(size_of::<ShardedCounter>(), SHARDS * CACHE_LINE);
}

#[test]
fn one_thread() {
    let c = ShardedCounter::new();
    assert_eq!(c.read(), 0);
    c.add(0, 5);
    c.add(3, 7);
    c.add(11, 1);
    assert_eq!(c.read(), 13);
    assert_eq!(c.shard(3), 8, "the hint picks the shard");
}

const ADDERS: usize = 8;
const ADDS: u64 = 100_000;

#[test]
fn no_add_is_lost() {
    deadline(60, || {
        let c = ShardedCounter::new();
        thread::scope(|s| {
            for i in 0..ADDERS {
                let c = &c;
                s.spawn(move || {
                    for _ in 0..ADDS {
                        c.add(i % 3, 1);
                    }
                });
            }
        });
        assert_eq!(c.read(), ADDERS as u64 * ADDS);
    });
}

#[test]
fn reads_while_adding_only_go_up() {
    deadline(60, || {
        let c = ShardedCounter::new();
        let done = AtomicBool::new(false);
        let bad = thread::scope(|s| {
            let watcher = s.spawn(|| {
                let (mut last, mut bad) = (0, 0);
                while !done.load(SeqCst) {
                    let v = c.read();
                    if v < last || v > ADDERS as u64 * ADDS {
                        bad += 1;
                    }
                    last = v;
                }
                bad
            });
            let adders: Vec<_> = (0..ADDERS)
                .map(|i| {
                    let c = &c;
                    s.spawn(move || {
                        for _ in 0..ADDS {
                            c.add(i, 1);
                        }
                    })
                })
                .collect();
            for a in adders {
                a.join().unwrap();
            }
            done.store(true, SeqCst);
            watcher.join().unwrap()
        });
        assert_eq!(bad, 0, "a read went down or past the total");
        assert_eq!(c.read(), ADDERS as u64 * ADDS);
    });
}
