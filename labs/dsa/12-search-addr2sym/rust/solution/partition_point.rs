/// For a predicate that is true for i < k and false for i >= k (over 0 <= i < n), return k,
/// with O(log n) calls to pred. Works for any n up to usize::MAX: the middle is computed
/// without overflowing. (slice::partition_point does the same on a slice.)
pub fn partition_point(n: usize, mut pred: impl FnMut(usize) -> bool) -> usize {
    let (mut lo, mut hi) = (0, n); // invariant: pred true below lo, false at and above hi
    while lo < hi {
        let mid = lo + (hi - lo) / 2; // (lo + hi) / 2 overflows for large n
        if pred(mid) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    lo
}
