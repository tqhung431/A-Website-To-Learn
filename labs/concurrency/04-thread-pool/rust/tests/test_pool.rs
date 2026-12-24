//! Tests for Lab 4.1 (Rust). `deadline` turns a hang into a failed test.

use conc_thread_pool::ThreadPool;
use labtest::deadline;
use std::sync::atomic::{AtomicUsize, Ordering::SeqCst};
use std::sync::{mpsc, Arc, Barrier};
use std::thread;
use std::time::Duration;

#[test]
#[should_panic(expected = "1..=64")]
fn rejects_bad_sizes() {
    let _ = ThreadPool::new(0);
}

#[test]
fn runs_every_job_and_wait_waits() {
    deadline(60, || {
        let pool = ThreadPool::new(4);
        let n = Arc::new(AtomicUsize::new(0));
        for _ in 0..10_000 {
            let n = Arc::clone(&n);
            pool.execute(move || {
                n.fetch_add(1, SeqCst);
            })
            .unwrap();
        }
        pool.wait();
        assert_eq!(n.load(SeqCst), 10_000);
        for _ in 0..500 {
            let n = Arc::clone(&n);
            pool.execute(move || {
                n.fetch_add(1, SeqCst);
            })
            .unwrap();
        }
        pool.wait();
        assert_eq!(
            n.load(SeqCst),
            10_500,
            "the pool can be used again after wait"
        );
    });
}

#[test]
fn results_come_back_through_a_channel() {
    deadline(60, || {
        let pool = ThreadPool::new(4);
        let (tx, rx) = mpsc::channel();
        for i in 0..1000u64 {
            let tx = tx.clone();
            pool.execute(move || tx.send((i, i * i)).unwrap()).unwrap();
        }
        drop(tx);
        let mut got: Vec<_> = rx.iter().collect(); // ends when every sender is gone
        got.sort();
        assert_eq!(got.len(), 1000);
        assert!(got.iter().all(|&(i, sq)| sq == i * i));
    });
}

#[test]
fn jobs_run_in_parallel() {
    deadline(30, || {
        let pool = ThreadPool::new(4);
        let meet = Arc::new(Barrier::new(4));
        let met = Arc::new(AtomicUsize::new(0));
        for _ in 0..4 {
            let (meet, met) = (Arc::clone(&meet), Arc::clone(&met));
            pool.execute(move || {
                meet.wait();
                met.fetch_add(1, SeqCst);
            })
            .unwrap();
        }
        pool.wait();
        assert_eq!(met.load(SeqCst), 4);
    });
}

#[test]
fn wait_includes_running_jobs() {
    deadline(30, || {
        let pool = ThreadPool::new(2);
        let done = Arc::new(AtomicUsize::new(0));
        for _ in 0..4 {
            let done = Arc::clone(&done);
            pool.execute(move || {
                thread::sleep(Duration::from_millis(50));
                done.fetch_add(1, SeqCst);
            })
            .unwrap();
        }
        pool.wait();
        assert_eq!(
            done.load(SeqCst),
            4,
            "wait returned while jobs were still running"
        );
    });
}

fn tree(pool: &Arc<ThreadPool>, n: &Arc<AtomicUsize>, depth: u32) {
    n.fetch_add(1, SeqCst);
    if depth > 0 {
        for _ in 0..2 {
            let (p, n2) = (Arc::clone(pool), Arc::clone(n));
            pool.execute(move || tree(&p, &n2, depth - 1)).unwrap();
        }
    }
}

#[test]
fn jobs_can_submit_jobs() {
    deadline(60, || {
        let pool = Arc::new(ThreadPool::new(4));
        let n = Arc::new(AtomicUsize::new(0));
        let (p, n2) = (Arc::clone(&pool), Arc::clone(&n));
        pool.execute(move || tree(&p, &n2, 10)).unwrap();
        pool.wait();
        assert_eq!(n.load(SeqCst), 2047);
    });
}

#[test]
fn drop_runs_the_queued_jobs() {
    deadline(60, || {
        let n = Arc::new(AtomicUsize::new(0));
        {
            let pool = ThreadPool::new(2);
            for i in 0..1000 {
                let n = Arc::clone(&n);
                pool.execute(move || {
                    if i < 2 {
                        // keep both workers busy, so the rest is still queued at drop
                        thread::sleep(Duration::from_millis(50));
                    }
                    n.fetch_add(1, SeqCst);
                })
                .unwrap();
            }
        } // no wait(): drop itself must drain the queue
        assert_eq!(n.load(SeqCst), 1000);
    });
}
