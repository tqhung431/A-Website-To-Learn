//! Lab 6.1: three sorts on a slice, ordered by `less(a, b)` ("a goes before b").
//! You edit src/sorts.rs.
//!
//!   isort  insertion sort   stable    in place           O(n^2), very fast for small or nearly sorted n
//!   msort  merge sort       stable    a buffer of n      O(n log n) always
//!   hsort  heapsort         UNSTABLE  in place, no recursion   O(n log n) always
//!
//! The kernel's sort() is a heapsort for the reasons in the last row; list_sort() is a merge
//! sort, because it must be stable. In Rust, slice::sort is a stable merge-based sort and
//! slice::sort_unstable a quicksort that falls back to heapsort.
//!
//! Elements are moved (swap, mem::take), never cloned: T may own heap memory (String, Box).

#[cfg(not(feature = "sol"))]
#[allow(unused_variables, unused_imports, dead_code, unused_mut)]
mod sorts;
#[cfg(feature = "sol")]
#[path = "../solution/sorts.rs"]
mod sorts;

pub use sorts::{hsort, isort, msort};
