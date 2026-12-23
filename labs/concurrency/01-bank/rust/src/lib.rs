//! Lab 1.1: accounts that many threads move money between. You edit src/bank.rs:
//! `Bank::transfer` and `Bank::total`.
//!
//! In Rust a `Mutex<i64>` owns the balance: there is no way to touch it without locking,
//! so the data race of the C starter cannot be written. What the compiler cannot check is
//! the ORDER you take two locks in: "lock from, then to" still deadlocks when two transfers
//! go in opposite directions. That part is on you.

use std::sync::Mutex;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum TransferError {
    /// from == to, an index out of range, or amount <= 0
    Invalid,
    /// `from` has less than `amount`; nothing changes
    InsufficientFunds,
}

pub struct Bank {
    accounts: Vec<Mutex<i64>>,
}

impl Bank {
    /// `n` accounts holding `initial` each.
    pub fn new(n: usize, initial: i64) -> Bank {
        Bank {
            accounts: (0..n).map(|_| Mutex::new(initial)).collect(),
        }
    }

    pub fn len(&self) -> usize {
        self.accounts.len()
    }

    pub fn is_empty(&self) -> bool {
        self.accounts.is_empty()
    }

    /// One balance, under its lock.
    pub fn balance(&self, i: usize) -> i64 {
        *self.accounts[i].lock().unwrap()
    }
}

#[cfg(not(feature = "sol"))]
#[allow(unused_variables, unused_imports, unused_mut, dead_code)]
mod bank;
#[cfg(feature = "sol")]
#[path = "../solution/bank.rs"]
mod bank;
