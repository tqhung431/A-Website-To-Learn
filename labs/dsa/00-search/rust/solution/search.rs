/// Index of some element equal to `key`, scanning from the front.
pub fn linear_search(a: &[i32], key: i32) -> Option<usize> {
    a.iter().position(|&x| x == key)
}

/// Index of some element equal to `key` in the sorted slice `a`, in O(log n).
pub fn binary_search(a: &[i32], key: i32) -> Option<usize> {
    // Half-open range [lo, hi): empty when lo == hi.
    let (mut lo, mut hi) = (0, a.len());

    while lo < hi {
        let mid = lo + (hi - lo) / 2; // never (lo + hi) / 2: that can overflow
        if a[mid] == key {
            return Some(mid);
        } else if a[mid] < key {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    None
}
