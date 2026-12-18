//! Lab 0.1: linear and binary search. You edit src/search.rs; solution/search.rs is the answer.

#[cfg(not(feature = "sol"))]
#[allow(unused_variables, unused_imports, unused_mut, dead_code)]
mod search;
#[cfg(feature = "sol")]
#[path = "../solution/search.rs"]
mod search;

pub use search::{binary_search, linear_search};
