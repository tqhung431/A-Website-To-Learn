use std::cmp::Ordering;

use crate::{partition_point, Lookup, Sym};

/// By address, then by name: the order to sort a table in (t.sort_by(sym_cmp)).
pub fn sym_cmp(a: &Sym, b: &Sym) -> Ordering {
    a.addr.cmp(&b.addr).then_with(|| a.name.cmp(&b.name))
}

/// The symbol with the largest address <= addr (the first name if several share it).
pub fn sym_lookup(t: &[Sym], addr: u64) -> Option<Lookup<'_>> {
    let ub = partition_point(t.len(), |i| t[i].addr <= addr); // first symbol past addr
    if ub == 0 {
        return None; // below the first symbol
    }
    let at = t[ub - 1].addr;
    let first = partition_point(ub, |i| t[i].addr < at); // first alias at that address
    let size = t.get(ub).map_or(0, |next| next.addr - at);
    Some(Lookup { sym: &t[first], offset: addr - at, size })
}
