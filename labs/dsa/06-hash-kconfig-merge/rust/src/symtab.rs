use crate::{hlist_add_head, hlist_iter, SetResult, Sym, SymTab};

// TODO (Lab 3.2).
//
// fnv1a: h = 2166136261; for each BYTE b: h ^= b; h = h * 16777619 (wrapping_mul: the
//   overflow is part of the hash, and a plain * panics on overflow in a debug build).
// find: walk bucket bucket_index(name) with hlist_iter; each item is an index into self.syms.
// set:  Unchanged if the value is the same; Replaced after storing the new value; Added after
//   pushing a new Sym (owned Strings: to_string()) and adding its index to the bucket.
//   A replace must not move the symbol: first-seen order is the order of self.syms.

/// 32-bit FNV-1a over the bytes of s.
pub fn fnv1a(s: &str) -> u32 {
    todo!("fnv1a")
}

impl SymTab {
    pub fn find(&self, name: &str) -> Option<&Sym> {
        todo!("find")
    }

    pub fn set(&mut self, name: &str, value: &str) -> SetResult {
        todo!("set")
    }
}
