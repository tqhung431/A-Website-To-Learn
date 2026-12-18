//! Lab 1.2: a Linux-style circular doubly linked list, in safe Rust.
//!
//! The kernel's `list_head` is a pair of pointers embedded in each struct. Safe Rust cannot
//! hand out several mutable pointers into the same objects, so this version keeps the links
//! in an arena: `ListArena` is a `Vec` of `{next, prev}` pairs and a node is an INDEX into
//! it. Node `i` stands for item `i` of your own `Vec` (a task, a buffer...), the way
//! `container_of` maps a `list_head` back to its struct. One item can sit on two lists by
//! using two arenas, like a struct with two `list_head` fields.
//!
//! A list head is a node too, linked to itself when empty: same circle, same four writes.

/// "No link": what `del` leaves behind, like the kernel's LIST_POISON. Following it panics.
pub const NIL: usize = usize::MAX;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct Link {
    pub next: usize,
    pub prev: usize,
}

pub struct ListArena {
    links: Vec<Link>,
}

impl ListArena {
    /// An arena with `items` unlinked nodes, 0..items.
    pub fn new(items: usize) -> Self {
        ListArena { links: vec![Link { next: NIL, prev: NIL }; items] }
    }

    /// A new list head (an index past the items), already initialised as an empty list.
    pub fn new_head(&mut self) -> usize {
        self.links.push(Link { next: NIL, prev: NIL });
        let h = self.links.len() - 1;
        self.init(h);
        h
    }

    pub fn link(&self, n: usize) -> Link {
        self.links[n]
    }

    /// Item indices on the list `head`, front to back. Reading only: to unlink items while
    /// walking, collect them first (the borrow checker will remind you).
    pub fn iter(&self, head: usize) -> impl Iterator<Item = usize> + '_ {
        let mut p = self.links[head].next;
        std::iter::from_fn(move || {
            if p == head {
                None
            } else {
                let cur = p;
                p = self.links[p].next;
                Some(cur)
            }
        })
    }
}

#[cfg(not(feature = "sol"))]
#[allow(unused_variables, unused_imports, unused_mut, dead_code)]
mod list;
#[cfg(feature = "sol")]
#[path = "../solution/list.rs"]
mod list;
