//! Tests for Lab 1.1 (Rust). `deadline` turns a deadlock into a failed test.

use conc_bank::{Bank, TransferError};
use labtest::{deadline, Rng};
use std::sync::Arc;
use std::thread;

const ACCOUNTS: usize = 8;
const START: i64 = 1000;

#[test]
fn rules_in_one_thread() {
    let b = Bank::new(4, 100);
    assert_eq!(b.transfer(1, 1, 10), Err(TransferError::Invalid));
    assert_eq!(b.transfer(0, 4, 10), Err(TransferError::Invalid));
    assert_eq!(b.transfer(9, 0, 10), Err(TransferError::Invalid));
    assert_eq!(b.transfer(0, 1, 0), Err(TransferError::Invalid));
    assert_eq!(b.transfer(0, 1, -5), Err(TransferError::Invalid));
    assert_eq!(b.transfer(0, 1, 101), Err(TransferError::InsufficientFunds));
    assert_eq!(b.balance(0), 100);
    assert_eq!(b.transfer(0, 1, 30), Ok(()));
    assert_eq!(b.transfer(3, 2, 100), Ok(()));
    assert_eq!(
        [b.balance(0), b.balance(1), b.balance(2), b.balance(3)],
        [70, 130, 200, 0]
    );
    assert_eq!(b.total(), 400);
}

fn random_transfers(b: &Bank, seed: u64, ops: usize) -> usize {
    let mut rng = Rng::new(seed);
    let mut done = 0;
    for _ in 0..ops {
        let from = rng.below(b.len() as u64) as usize;
        let to = rng.below(b.len() as u64) as usize;
        let amount = 1 + rng.below(50) as i64;
        if b.transfer(from, to, amount).is_ok() {
            done += 1;
        }
    }
    done
}

#[test]
fn concurrent_transfers_keep_the_money() {
    deadline(60, || {
        let b = Bank::new(ACCOUNTS, START);
        let done: usize = thread::scope(|s| {
            let hs: Vec<_> = (0..8)
                .map(|i| {
                    s.spawn({
                        let b = &b;
                        move || random_transfers(b, 1000 + i, 40_000)
                    })
                })
                .collect();
            hs.into_iter().map(|h| h.join().unwrap()).sum()
        });
        assert!(done > 100_000, "only {done} transfers went through");
        assert_eq!(b.total(), ACCOUNTS as i64 * START);
        for i in 0..ACCOUNTS {
            assert!(b.balance(i) >= 0);
        }
    });
}

/// 0 -> 1 and 1 -> 0 at the same time: "lock from, then to" deadlocks here.
#[test]
fn opposite_directions_do_not_deadlock() {
    deadline(30, || {
        let b = Arc::new(Bank::new(2, START));
        let (b1, b2) = (Arc::clone(&b), Arc::clone(&b));
        let t1 = thread::spawn(move || {
            (0..200_000).for_each(|_| {
                let _ = b1.transfer(0, 1, 1);
            })
        });
        let t2 = thread::spawn(move || {
            (0..200_000).for_each(|_| {
                let _ = b2.transfer(1, 0, 1);
            })
        });
        t1.join().unwrap();
        t2.join().unwrap();
        assert_eq!(b.total(), 2 * START);
    });
}

/// While money moves, every total must still be exact.
#[test]
fn audit_during_transfers_sees_exact_total() {
    deadline(60, || {
        let b = Bank::new(ACCOUNTS, START);
        let bad = thread::scope(|s| {
            for i in 0..4 {
                let b = &b;
                s.spawn(move || random_transfers(b, 77 + i, 30_000));
            }
            let b = &b;
            s.spawn(move || {
                (0..3000)
                    .filter(|_| b.total() != ACCOUNTS as i64 * START)
                    .count()
            })
            .join()
            .unwrap()
        });
        assert_eq!(bad, 0, "{bad} audits saw a total that was off");
        assert_eq!(b.total(), ACCOUNTS as i64 * START);
    });
}
