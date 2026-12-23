//! Lab 1.1, reference solution: locks are always taken in index order.

use crate::{Bank, TransferError};

impl Bank {
    pub fn transfer(&self, from: usize, to: usize, amount: i64) -> Result<(), TransferError> {
        if from == to || from >= self.len() || to >= self.len() || amount <= 0 {
            return Err(TransferError::Invalid);
        }
        let (lo, hi) = (from.min(to), from.max(to));
        let mut g_lo = self.accounts[lo].lock().unwrap(); // lower index first, always
        let mut g_hi = self.accounts[hi].lock().unwrap();
        let (src, dst) = if from < to {
            (&mut *g_lo, &mut *g_hi)
        } else {
            (&mut *g_hi, &mut *g_lo)
        };
        if *src < amount {
            return Err(TransferError::InsufficientFunds);
        }
        *src -= amount;
        *dst += amount;
        Ok(()) // both guards drop here: the locks are released
    }

    pub fn total(&self) -> i64 {
        let guards: Vec<_> = self.accounts.iter().map(|m| m.lock().unwrap()).collect();
        guards.iter().map(|g| **g).sum()
    }
}
