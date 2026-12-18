// TODO (Lab 6.2): binary search on the half-open range [lo, hi) = [0, n).
//   Invariant: pred is true below lo and false at and above hi.
//   mid = lo + (hi - lo) / 2 (never (lo + hi) / 2: in a debug build that overflow panics).
//   pred(mid) true -> lo = mid + 1, else hi = mid. Return lo.
//   (Not slice::partition_point: the point is to write it yourself.)

/// For a predicate that is true for i < k and false for i >= k (over 0 <= i < n), return k,
/// with O(log n) calls to pred.
pub fn partition_point(n: usize, mut pred: impl FnMut(usize) -> bool) -> usize {
    todo!("partition_point")
}
