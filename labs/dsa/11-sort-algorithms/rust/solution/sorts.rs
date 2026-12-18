use std::mem;

pub fn isort<T, F: FnMut(&T, &T) -> bool>(a: &mut [T], mut less: F) {
    for i in 1..a.len() {
        // Swap the new element left while its left neighbour is STRICTLY greater: equal
        // elements never pass each other, so the sort is stable.
        let mut j = i;
        while j > 0 && less(&a[j], &a[j - 1]) {
            a.swap(j - 1, j);
            j -= 1;
        }
    }
}

/// Merge the sorted runs src[lo..mid] and src[mid..hi] into dst[lo..hi].
fn merge_runs<T: Default, F: FnMut(&T, &T) -> bool>(
    src: &mut [T],
    dst: &mut [T],
    lo: usize,
    mid: usize,
    hi: usize,
    less: &mut F,
) {
    let (mut i, mut j) = (lo, mid);
    for slot in &mut dst[lo..hi] {
        // Take from the RIGHT run only if it is strictly smaller: ties go left, which is
        // what makes the sort stable.
        let from_right = j < hi && (i >= mid || less(&src[j], &src[i]));
        let k = if from_right { &mut j } else { &mut i };
        *slot = mem::take(&mut src[*k]); // move the element; a default value stays behind
        *k += 1;
    }
}

/// `buf` must have at least a.len() elements; its contents do not matter.
/// T: Default lets mem::take move elements without `unsafe` (std's sort uses raw copies).
pub fn msort<T: Default, F: FnMut(&T, &T) -> bool>(a: &mut [T], buf: &mut [T], mut less: F) {
    let n = a.len();
    let buf = &mut buf[..n];
    let mut in_a = true; // where the current runs are

    // Bottom-up: merge runs of width 1, 2, 4, ... alternating between the two slices.
    // No recursion, so stack use is constant.
    let mut w = 1;
    while w < n {
        let (src, dst): (&mut [T], &mut [T]) = if in_a { (&mut *a, &mut *buf) } else { (&mut *buf, &mut *a) };
        for lo in (0..n).step_by(2 * w) {
            merge_runs(src, dst, lo, (lo + w).min(n), (lo + 2 * w).min(n), &mut less);
        }
        in_a = !in_a;
        w *= 2;
    }
    if !in_a {
        a.swap_with_slice(buf); // the result ended up in buf
    }
}

fn heap_sift_down<T, F: FnMut(&T, &T) -> bool>(a: &mut [T], mut i: usize, n: usize, less: &mut F) {
    loop {
        let mut c = 2 * i + 1;
        if c >= n {
            return;
        }
        if c + 1 < n && less(&a[c], &a[c + 1]) {
            c += 1; // the larger child: this is a MAX-heap
        }
        if !less(&a[i], &a[c]) {
            return;
        }
        a.swap(i, c);
        i = c;
    }
}

pub fn hsort<T, F: FnMut(&T, &T) -> bool>(a: &mut [T], mut less: F) {
    let n = a.len();
    // Build a max-heap bottom-up in O(n): sift down every parent, last one first.
    for i in (0..n / 2).rev() {
        heap_sift_down(a, i, n, &mut less);
    }
    // Move the maximum to the end, shrink the heap, repair the root.
    for end in (1..n).rev() {
        a.swap(0, end);
        heap_sift_down(a, 0, end, &mut less);
    }
}
