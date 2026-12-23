//! Tests for Lab 2.1 (Rust). `deadline` turns a thread that sleeps forever into a failure.

use conc_blocking_queue::BlockingQueue;
use labtest::deadline;
use std::sync::atomic::{AtomicBool, Ordering};
use std::thread;
use std::time::Duration;

const PAUSE: Duration = Duration::from_millis(100);

#[test]
fn fifo_in_one_thread() {
    let q = BlockingQueue::new(3);
    for i in 1..=3 {
        assert_eq!(q.push(i), Ok(()));
    }
    assert_eq!(q.len(), 3);
    for want in 1..=3 {
        assert_eq!(q.pop(), Some(want));
    }
}

#[test]
#[should_panic(expected = "capacity")]
fn zero_capacity_is_rejected() {
    let _ = BlockingQueue::<i32>::new(0);
}

#[test]
fn push_waits_while_full() {
    deadline(30, || {
        let q = BlockingQueue::new(2);
        q.push(1).unwrap();
        q.push(2).unwrap();
        let done = AtomicBool::new(false);
        thread::scope(|s| {
            let h = s.spawn(|| {
                let r = q.push(3);
                done.store(true, Ordering::SeqCst);
                r
            });
            thread::sleep(PAUSE);
            assert!(
                !done.load(Ordering::SeqCst),
                "push returned while the queue was full"
            );
            assert_eq!(q.pop(), Some(1));
            assert_eq!(h.join().unwrap(), Ok(()));
        });
        assert_eq!(q.len(), 2);
    });
}

#[test]
fn pop_waits_while_empty() {
    deadline(30, || {
        let q = BlockingQueue::new(4);
        let done = AtomicBool::new(false);
        thread::scope(|s| {
            let h = s.spawn(|| {
                let v = q.pop();
                done.store(true, Ordering::SeqCst);
                v
            });
            thread::sleep(PAUSE);
            assert!(
                !done.load(Ordering::SeqCst),
                "pop returned while the queue was empty"
            );
            q.push(42).unwrap();
            assert_eq!(h.join().unwrap(), Some(42));
        });
    });
}

#[test]
fn close_wakes_every_waiter() {
    deadline(30, || {
        let empty = BlockingQueue::<i32>::new(4);
        let full = BlockingQueue::new(1);
        full.push(7).unwrap();
        thread::scope(|s| {
            let pops: Vec<_> = (0..3).map(|_| s.spawn(|| empty.pop())).collect();
            let push = s.spawn(|| full.push(8));
            thread::sleep(PAUSE);
            empty.close();
            full.close();
            for p in pops {
                assert_eq!(p.join().unwrap(), None);
            }
            assert_eq!(
                push.join().unwrap(),
                Err(8),
                "a push cut short by close gives the item back"
            );
        });
        assert_eq!(full.pop(), Some(7));
        assert_eq!(full.pop(), None);
    });
}

#[test]
fn close_then_drain() {
    let q = BlockingQueue::new(4);
    q.push(1).unwrap();
    q.push(2).unwrap();
    q.close();
    assert_eq!(q.push(3), Err(3));
    assert_eq!(q.pop(), Some(1));
    assert_eq!(q.pop(), Some(2));
    assert_eq!(q.pop(), None);
    assert_eq!(q.pop(), None);
}

#[test]
fn producers_and_consumers_lose_nothing() {
    const PRODUCERS: u64 = 4;
    const CONSUMERS: usize = 4;
    const PER: u64 = 20_000;
    deadline(60, || {
        let q = BlockingQueue::new(8);
        let results = thread::scope(|s| {
            let consumers: Vec<_> = (0..CONSUMERS)
                .map(|_| {
                    s.spawn(|| {
                        let (mut count, mut sum, mut out_of_order) = (0u64, 0u64, 0u64);
                        let mut last = [None::<u64>; PRODUCERS as usize];
                        while let Some(v) = q.pop() {
                            let (p, i) = ((v / 1_000_000) as usize, v % 1_000_000);
                            if last[p].is_some_and(|l| i <= l) {
                                out_of_order += 1;
                            }
                            last[p] = Some(i);
                            count += 1;
                            sum += v;
                        }
                        (count, sum, out_of_order)
                    })
                })
                .collect();
            let producers: Vec<_> = (0..PRODUCERS)
                .map(|p| {
                    let q = &q;
                    s.spawn(move || {
                        (0..PER)
                            .filter(|i| q.push(p * 1_000_000 + i).is_err())
                            .count()
                    })
                })
                .collect();
            let failed: usize = producers.into_iter().map(|h| h.join().unwrap()).sum();
            q.close();
            let seen: Vec<_> = consumers.into_iter().map(|h| h.join().unwrap()).collect();
            (failed, seen)
        });
        let (failed, seen) = results;
        let want_sum: u64 = (0..PRODUCERS)
            .flat_map(|p| (0..PER).map(move |i| p * 1_000_000 + i))
            .sum();
        assert_eq!(failed, 0);
        assert_eq!(seen.iter().map(|r| r.0).sum::<u64>(), PRODUCERS * PER);
        assert_eq!(seen.iter().map(|r| r.1).sum::<u64>(), want_sum);
        assert_eq!(
            seen.iter().map(|r| r.2).sum::<u64>(),
            0,
            "one producer's items came out of order"
        );
    });
}
