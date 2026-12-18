use crate::{BitTable, Feature, KnapsackResult};

// TODO (Lab 7.1).
//
// dp: a Vec of budget + 1 zeros, dp[c] = best value with capacity c using the features so
// far. For each feature i, for c from budget DOWN to f[i].kib ((x.kib..=budget).rev()):
//     if dp[c - kib] + value > dp[c]: update dp[c] and keep.set(i, c).
// Why down? dp[c - kib] must still be the value from BEFORE feature i.
// keep = BitTable::new(n, budget + 1).
//
// Rebuild: w = budget; for i from n - 1 down to 0: if keep.get(i, w), feature i is chosen
// and w -= its kib. The best value is dp[budget].

/// Best total value of a subset with total kib <= budget, and that subset.
pub fn knapsack(f: &[Feature], budget: u32) -> KnapsackResult {
    todo!("knapsack")
}
