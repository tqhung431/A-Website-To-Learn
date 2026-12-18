use crate::{BitTable, Feature, KnapsackResult};

/// Best total value of a subset with total kib <= budget, and that subset.
/// O(n * budget) time; memory: one dp row of budget + 1 values and n * (budget + 1) bits.
pub fn knapsack(f: &[Feature], budget: u32) -> KnapsackResult {
    let cols = budget as usize + 1;
    let mut dp = vec![0u32; cols]; // dp[c] = best value with capacity c so far
    let mut keep = BitTable::new(f.len(), cols); // bit (i, c): feature i improved dp[c]

    for (i, x) in f.iter().enumerate() {
        // Go DOWN so that dp[c - kib] still holds the value WITHOUT feature i: going up
        // would let one feature be taken twice. (rev() also avoids the unsigned c-- at 0.)
        for c in (x.kib..=budget).rev() {
            let with = dp[(c - x.kib) as usize] + x.value;
            if with > dp[c as usize] {
                dp[c as usize] = with;
                keep.set(i, c as usize);
            }
        }
    }
    // Walk back from the last feature: if feature i improved capacity w, it is in.
    let mut chosen = vec![false; f.len()];
    let mut w = budget;
    for i in (0..f.len()).rev() {
        if keep.get(i, w as usize) {
            chosen[i] = true;
            w -= f[i].kib;
        }
    }
    KnapsackResult { value: dp[budget as usize], chosen }
}
