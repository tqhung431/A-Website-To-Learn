//! Lab 4.2: a memory map of non-overlapping address ranges in a binary search tree with
//! parent links (the shape of the kernel's rbtree, without the balancing).
//! You edit src/bst.rs (`first`, `next`, `erase`) and src/region.rs (`insert`, `find`).
//!
//! The C version embeds `struct bst_node` in each region and links them with pointers. Here
//! the map owns its regions in an arena (a Vec) and the links are `Option<RegionId>`
//! indices: the same algorithms, without `unsafe`. A RegionId stays valid for the life of
//! the map, like a pointer to a region the driver owns.

// The starter leaves given helpers unused until you write the TODOs.
#![cfg_attr(not(feature = "sol"), allow(dead_code))]

#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub struct RegionId(pub usize);

#[derive(Debug, Clone, Default, PartialEq, Eq)]
pub struct Region {
    pub base: u64,
    pub size: u64,
    pub name: String,
}

impl Region {
    /// The last byte, inclusive: base + size would overflow for a region that ends at 2^64.
    pub fn last(&self) -> u64 {
        self.base + (self.size - 1)
    }
}

#[derive(Debug, Clone, Copy, Default, PartialEq, Eq)]
pub struct Links {
    pub parent: Option<RegionId>,
    pub left: Option<RegionId>,
    pub right: Option<RegionId>,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum InsertError {
    /// size is 0, or base + size - 1 overflows past 2^64 - 1.
    Invalid,
    /// The region overlaps one already in the map (this one).
    Overlap(RegionId),
}

#[derive(Default)]
pub struct MemoryMap {
    regions: Vec<Region>,
    links: Vec<Links>,
    root: Option<RegionId>,
}

impl MemoryMap {
    pub fn new() -> Self {
        Self::default()
    }

    /// A new region owned by the map, not yet in the tree (call insert).
    pub fn add_region(&mut self, base: u64, size: u64, name: &str) -> RegionId {
        self.regions.push(Region { base, size, name: name.to_string() });
        self.links.push(Links::default());
        RegionId(self.regions.len() - 1)
    }

    /// Change the range of a region that is NOT in the tree (panics otherwise).
    pub fn set_range(&mut self, id: RegionId, base: u64, size: u64) {
        assert!(!self.is_linked(id), "set_range on a region that is in the tree");
        self.regions[id.0].base = base;
        self.regions[id.0].size = size;
    }

    pub fn region(&self, id: RegionId) -> &Region {
        &self.regions[id.0]
    }

    pub fn links(&self, id: RegionId) -> Links {
        self.links[id.0]
    }

    pub fn root(&self) -> Option<RegionId> {
        self.root
    }

    pub fn is_linked(&self, id: RegionId) -> bool {
        self.root == Some(id) || self.links[id.0] != Links::default()
    }

    /// Hook a new leaf under `parent` (None: as the root), on its left or right side.
    /// Given, like rb_link_node.
    fn link_node(&mut self, id: RegionId, parent: Option<RegionId>, left: bool) {
        self.links[id.0] = Links { parent, left: None, right: None };
        match parent {
            None => self.root = Some(id),
            Some(p) if left => self.links[p.0].left = Some(id),
            Some(p) => self.links[p.0].right = Some(id),
        }
    }

    /// 0 for an empty tree.
    pub fn height(&self) -> usize {
        fn h(m: &MemoryMap, n: Option<RegionId>) -> usize {
            n.map_or(0, |n| 1 + h(m, m.links[n.0].left).max(h(m, m.links[n.0].right)))
        }
        h(self, self.root)
    }

    /// Number of nodes, or None if a parent link is wrong (or the links form a cycle).
    pub fn check_links(&self) -> Option<usize> {
        fn check(m: &MemoryMap, n: Option<RegionId>, parent: Option<RegionId>, budget: usize) -> Option<usize> {
            let Some(n) = n else { return Some(0) };
            if m.links[n.0].parent != parent || budget == 0 {
                return None;
            }
            let l = check(m, m.links[n.0].left, Some(n), budget - 1)?;
            let r = check(m, m.links[n.0].right, Some(n), budget - 1)?;
            Some(1 + l + r)
        }
        check(self, self.root, None, self.regions.len() + 1)
    }
}

#[cfg(not(feature = "sol"))]
#[allow(unused_variables, unused_imports, unused_mut, dead_code)]
mod bst;
#[cfg(feature = "sol")]
#[path = "../solution/bst.rs"]
mod bst;

#[cfg(not(feature = "sol"))]
#[allow(unused_variables, unused_imports, unused_mut, dead_code)]
mod region;
#[cfg(feature = "sol")]
#[path = "../solution/region.rs"]
mod region;
