use std::mem;

// TODO (Lab 6.1). Order everything with less(&x, &y) only; never clone elements.
//
// isort: for i in 1..n, swap a[j] left while less(&a[j], &a[j - 1]). Strictly less: equal
//   elements never pass each other (stable).
// msort: bottom-up. Merge runs of width w = 1, 2, 4, ... from one slice into the other,
//   swapping the roles of a and buf after each pass; if the result ends in buf, move it back
//   (slice::swap_with_slice). Merging takes from the RIGHT run only if strictly smaller
//   (stable). Move an element with *slot = mem::take(&mut src[k]): that is why T: Default.
//   Tip: `let (src, dst): (&mut [T], &mut [T]) = if in_a { (&mut *a, &mut *buf) } else { .. };`
// hsort: build a MAX-heap (sift down i = n/2 - 1 down to 0), then repeatedly swap the root
//   with the last element of the heap and sift the new root down in the smaller heap.

pub fn isort<T, F: FnMut(&T, &T) -> bool>(a: &mut [T], mut less: F) {
    todo!("isort")
}

/// `buf` must have at least a.len() elements; its contents do not matter.
pub fn msort<T: Default, F: FnMut(&T, &T) -> bool>(a: &mut [T], buf: &mut [T], mut less: F) {
    todo!("msort")
}

pub fn hsort<T, F: FnMut(&T, &T) -> bool>(a: &mut [T], mut less: F) {
    todo!("hsort")
}
