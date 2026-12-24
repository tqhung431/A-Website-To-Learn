//! Tests for Lab 6.1 (Rust).

use conc_lockfree_stack::{tag_of, LockFreeStack, EMPTY};
use labtest::deadline;
use std::cell::Cell;
use std::sync::atomic::{AtomicBool, AtomicU32, AtomicU64, Ordering::SeqCst};
use std::sync::{Barrier, OnceLock};
use std::thread;

#[test]
fn lifo_in_one_thread() {
    let s = LockFreeStack::new(4);
    assert_eq!(s.pop(), EMPTY);
    s.push(2);
    s.push(0);
    s.push(3);
    assert_eq!(s.pop(), 3);
    assert_eq!(s.pop(), 0);
    s.push(1);
    assert_eq!(s.pop(), 1);
    assert_eq!(s.pop(), 2);
    assert_eq!(s.pop(), EMPTY);
}

#[test]
fn every_change_bumps_the_tag() {
    let s = LockFreeStack::new(2);
    let t0 = tag_of(s.head());
    s.push(0);
    s.pop();
    assert_ne!(tag_of(s.head()), t0, "push + pop left the same head word");
}

#[test]
fn the_tag_wraps_around() {
    let s = LockFreeStack::with_tag(2, u32::MAX);
    s.push(0); // tag u32::MAX + 1 wraps to 0: a debug build panics on a plain `+ 1`
    assert_eq!(tag_of(s.head()), 0);
    assert_eq!(s.pop(), 0);
    assert_eq!(s.pop(), EMPTY);
}

// ABA replayed step by step. Stack 0 -> 1 -> 2. Thread A reads top 0, next 1, and pauses
// before its CAS. Main pops 0, pops 1 (main owns node 1 now), pushes 0: the stack is 0 -> 2.
// Without a tag, A's CAS succeeds and puts node 1 back on top.
thread_local!(static IS_A: Cell<bool> = const { Cell::new(false) });
static A_CALLS: AtomicU32 = AtomicU32::new(0);
static PAUSED: OnceLock<Barrier> = OnceLock::new();
static RESUME: OnceLock<Barrier> = OnceLock::new();

fn aba_hook() {
    if IS_A.with(|a| a.get()) && A_CALLS.fetch_add(1, SeqCst) == 0 {
        PAUSED.get().unwrap().wait();
        RESUME.get().unwrap().wait();
    }
}

#[test]
fn aba_does_not_corrupt_the_stack() {
    deadline(30, || {
        PAUSED.get_or_init(|| Barrier::new(2));
        RESUME.get_or_init(|| Barrier::new(2));
        let s = LockFreeStack::with_hook(3, Some(aba_hook));
        s.push(2);
        s.push(1);
        s.push(0);
        let (m0, m1, a_got) = thread::scope(|sc| {
            let a = sc.spawn(|| {
                IS_A.with(|x| x.set(true));
                s.pop()
            });
            PAUSED.get().unwrap().wait(); // A is between reading next and its CAS
            let (m0, m1) = (s.pop(), s.pop());
            s.push(m0);
            RESUME.get().unwrap().wait();
            (m0, m1, a.join().unwrap())
        });
        assert_eq!((m0, m1), (0, 1));
        assert_eq!(a_got, 0, "A should retry and pop the new top");
        assert!(
            A_CALLS.load(SeqCst) >= 2,
            "A's first CAS should have failed"
        );
        assert_eq!(
            s.pop(),
            2,
            "node 1 belongs to main, it must not be on the stack"
        );
        assert_eq!(s.pop(), EMPTY);
    });
}

#[test]
fn stress_no_node_lost_or_duplicated() {
    deadline(60, || {
        const NODES: u32 = 64;
        let s = LockFreeStack::new(NODES);
        let owner: Vec<AtomicBool> = (0..NODES).map(|_| AtomicBool::new(false)).collect();
        for i in 0..NODES {
            s.push(i);
        }
        let (doubles, pops) = (AtomicU64::new(0), AtomicU64::new(0));
        thread::scope(|sc| {
            for _ in 0..4 {
                sc.spawn(|| {
                    for _ in 0..50_000 {
                        let idx = s.pop();
                        if idx == EMPTY {
                            continue;
                        }
                        if idx >= NODES || owner[idx as usize].swap(true, SeqCst) {
                            doubles.fetch_add(1, SeqCst);
                            continue;
                        }
                        pops.fetch_add(1, SeqCst);
                        owner[idx as usize].store(false, SeqCst);
                        s.push(idx);
                    }
                });
            }
        });
        assert_eq!(doubles.load(SeqCst), 0, "two threads popped the same node");
        assert!(pops.load(SeqCst) > 100_000);
        let mut seen = vec![false; NODES as usize];
        let mut count = 0;
        loop {
            let idx = s.pop();
            if idx == EMPTY || count > NODES {
                break;
            }
            assert!(
                idx < NODES && !seen[idx as usize],
                "node {idx} is on the stack twice"
            );
            seen[idx as usize] = true;
            count += 1;
        }
        assert_eq!(count, NODES, "nodes were lost");
    });
}
