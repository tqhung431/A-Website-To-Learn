//! Lab 3.2: a chained hash table of Kconfig symbols, and a `.config` fragment merger.
//! You edit src/hlist.rs (`hlist_add_head`, `hlist_remove`) and src/symtab.rs
//! (`fnv1a`, `SymTab::find`, `SymTab::set`). src/kconfig.rs (given) reads and merges files.
//!
//! Each bucket is a singly linked list with a one-pointer head, like the kernel's `hlist`:
//! `Option<Box<HNode<T>>>`. The kernel's `pprev` (the address of the pointer that points to
//! a node) becomes, in Rust, a `&mut Option<Box<..>>` cursor that walks down the list.

// The starter leaves given helpers unused until you write the TODOs.
#![cfg_attr(not(feature = "sol"), allow(dead_code))]

/// One node of a bucket list.
pub struct HNode<T> {
    pub item: T,
    pub next: Option<Box<HNode<T>>>,
}

/// A bucket: None when empty.
pub type HList<T> = Option<Box<HNode<T>>>;

/// Walk a bucket front to back.
pub fn hlist_iter<T>(head: &HList<T>) -> impl Iterator<Item = &T> {
    let mut p = head.as_deref();
    std::iter::from_fn(move || {
        let node = p?;
        p = node.next.as_deref();
        Some(&node.item)
    })
}

pub const SYMTAB_BITS: u32 = 9; // 512 buckets: about 2 symbols per bucket for a big defconfig
pub const SYMTAB_SIZE: usize = 1 << SYMTAB_BITS;

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct Sym {
    pub name: String,
    pub value: String, // "y", "m", "n" (from "# ... is not set"), or a literal
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum SetResult {
    Added,
    Replaced,
    Unchanged,
}

#[derive(Debug, Default, PartialEq, Eq)]
pub struct Stats {
    pub longest: usize,
    pub empty: usize,
}

/// The symbols in first-seen order (a Vec, which owns them), plus 512 buckets of indices
/// into that Vec for O(1) lookup by name.
pub struct SymTab {
    syms: Vec<Sym>,
    buckets: Vec<HList<u32>>,
}

impl Default for SymTab {
    fn default() -> Self {
        Self::new()
    }
}

impl SymTab {
    pub fn new() -> Self {
        SymTab { syms: Vec::new(), buckets: (0..SYMTAB_SIZE).map(|_| None).collect() }
    }

    pub fn len(&self) -> usize {
        self.syms.len()
    }

    pub fn is_empty(&self) -> bool {
        self.syms.is_empty()
    }

    /// Every symbol, in the order it was first seen.
    pub fn all(&self) -> &[Sym] {
        &self.syms
    }

    pub fn bucket_index(name: &str) -> usize {
        // SYMTAB_SIZE is a power of two: keep the low bits. FNV-1a mixes well enough for that.
        fnv1a(name) as usize & (SYMTAB_SIZE - 1)
    }

    /// Indices (into all()) of the symbols in bucket i.
    pub fn bucket(&self, i: usize) -> impl Iterator<Item = u32> + '_ {
        hlist_iter(&self.buckets[i]).copied()
    }

    pub fn stats(&self) -> Stats {
        let mut st = Stats::default();
        for b in &self.buckets {
            let n = hlist_iter(b).count();
            st.empty += (n == 0) as usize;
            st.longest = st.longest.max(n);
        }
        st
    }

    /// For the tests only: rename a symbol but leave it in the bucket of its old name, to
    /// check that find() looks in one bucket (the new name's) and not at every symbol.
    #[doc(hidden)]
    pub fn rename_in_place(&mut self, old: &str, new: &str) {
        if let Some(s) = self.syms.iter_mut().find(|s| s.name == old) {
            s.name = new.to_string();
        }
    }

    pub fn clear(&mut self) {
        self.syms.clear();
        self.buckets.iter_mut().for_each(|b| *b = None);
    }
}

#[cfg(not(feature = "sol"))]
#[allow(unused_variables, unused_imports, dead_code, unused_mut)]
mod hlist;
#[cfg(feature = "sol")]
#[path = "../solution/hlist.rs"]
mod hlist;

#[cfg(not(feature = "sol"))]
#[allow(unused_variables, unused_imports, unused_mut, dead_code)]
mod symtab;
#[cfg(feature = "sol")]
#[path = "../solution/symtab.rs"]
mod symtab;

pub mod kconfig;

pub use hlist::{hlist_add_head, hlist_remove};
pub use symtab::fnv1a;
