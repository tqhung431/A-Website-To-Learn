use std::cmp::Ordering;

use crate::{partition_point, Lookup, Sym};

// TODO (Lab 6.2).
//
// sym_cmp: compare addr first, then name (Ordering::then_with).
// sym_lookup: on a table sorted with sym_cmp,
//   ub = partition_point(len, |i| t[i].addr <= addr)   the first symbol PAST addr
//   None if ub == 0; otherwise the symbol is at address at = t[ub - 1].addr, but several
//   names may share it: take the FIRST one, with another partition_point (addr < at).
//   size = next larger address - at, or 0 if there is none.

/// By address, then by name: the order to sort a table in (t.sort_by(sym_cmp)).
pub fn sym_cmp(a: &Sym, b: &Sym) -> Ordering {
    todo!("sym_cmp")
}

/// The symbol with the largest address <= addr (the first name if several share it).
pub fn sym_lookup(t: &[Sym], addr: u64) -> Option<Lookup<'_>> {
    todo!("sym_lookup")
}
