//! Lab 1.1: you write `transfer` and `total`.

use crate::{Bank, TransferError};

impl Bank {
    /// Move `amount` from `from` to `to`, all or nothing.
    pub fn transfer(&self, from: usize, to: usize, amount: i64) -> Result<(), TransferError> {
        // TODO:
        // 1. Reject from == to, indices >= self.len(), amount <= 0 with TransferError::Invalid.
        // 2. Lock the LOWER index first, then the higher one, and keep both guards alive
        //    until the end (a guard unlocks when it is dropped).
        // 3. Work out which guard is `from` and which is `to`, check the funds, move.
        todo!("transfer")
    }

    /// The sum of all balances as one consistent snapshot.
    pub fn total(&self) -> i64 {
        // TODO: lock every account in index order and keep ALL the guards (collect them
        // into a Vec) while you add up; locking one at a time is not a snapshot.
        todo!("total")
    }
}
