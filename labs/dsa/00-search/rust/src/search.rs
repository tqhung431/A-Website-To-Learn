/// Index of some element equal to `key`, scanning from the front.
pub fn linear_search(a: &[i32], key: i32) -> Option<usize> {
    a.iter().position(|&x| x == key)
}

/// Index of some element equal to `key` in the sorted slice `a`, in O(log n).
pub fn binary_search(a: &[i32], key: i32) -> Option<usize> {
    // TODO (Lab 0.1): binary search on the half-open range [lo, hi).
    //  - Start with lo = 0, hi = a.len().
    //  - Compute the middle as lo + (hi - lo) / 2, never (lo + hi) / 2.
    //  - Loop while lo < hi; return None when the range is empty.
    //  (Not a.binary_search(&key): the point is to write it yourself.)
    todo!("binary_search")
}
