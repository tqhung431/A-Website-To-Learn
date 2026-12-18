//! Lab 6.2: decode raw addresses in a kernel oops with System.map and binary search.
//! You edit src/partition_point.rs (the one binary search) and src/search.rs
//! (`sym_cmp`, `sym_lookup`). `symtab_load` is given.

#[derive(Debug, Clone, Default, PartialEq, Eq)]
pub struct Sym {
    pub addr: u64,
    pub kind: char, // nm type letter: T/t = code, D/d = data, ...
    pub name: String,
}

/// Where an address falls: `offset` bytes into `sym`, which is `size` bytes long
/// (the distance to the next larger address; 0 for the last symbol: size unknown).
#[derive(Debug, Clone, Copy)]
pub struct Lookup<'a> {
    pub sym: &'a Sym,
    pub offset: u64,
    pub size: u64,
}

/// Lines "address type name" (nm / System.map); keeps code symbols only (T t W w).
pub fn symtab_load(text: &str) -> Vec<Sym> {
    text.lines()
        .filter_map(|line| {
            let mut it = line.split_whitespace();
            let addr = u64::from_str_radix(it.next()?, 16).ok()?;
            let kind = it.next()?.chars().next()?;
            let name = it.next()?;
            "TtWw".contains(kind).then(|| Sym { addr, kind, name: name.to_string() })
        })
        .collect()
}

#[cfg(not(feature = "sol"))]
#[allow(unused_variables, unused_imports, unused_mut, dead_code)]
mod partition_point;
#[cfg(feature = "sol")]
#[path = "../solution/partition_point.rs"]
mod partition_point;

#[cfg(not(feature = "sol"))]
#[allow(unused_variables, unused_imports, unused_mut, dead_code)]
mod search;
#[cfg(feature = "sol")]
#[path = "../solution/search.rs"]
mod search;

pub use partition_point::partition_point;
pub use search::{sym_cmp, sym_lookup};
