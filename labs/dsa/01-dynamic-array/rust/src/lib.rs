//! Lab 1.1: a growable array, written by hand. You edit src/dyn_array.rs.
//!
//! The buffer is a `Box<[Option<T>]>`: `capacity` slots, the first `len` of them `Some`.
//! That keeps the lab free of `unsafe`; `std::vec::Vec` uses raw, uninitialised memory instead.

/// Why a reserve, push or insert failed: the error values of the C version, as a type.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum VecError {
    /// The requested capacity cannot be allocated (more bytes than `isize::MAX`).
    CapacityOverflow,
    /// The index is past the end.
    OutOfRange,
}

#[cfg(not(feature = "sol"))]
#[allow(unused_variables, unused_imports, unused_mut, dead_code)]
mod dyn_array;
#[cfg(feature = "sol")]
#[path = "../solution/dyn_array.rs"]
mod dyn_array;

pub use dyn_array::DynArray;
