use crate::{Links, MemoryMap, RegionId};

// TODO (Lab 4.2). self.links[id.0] holds parent / left / right of a node (Option<RegionId>),
// self.root the root.
//
// first:  leftmost node from the root.
// next:   if n has a right subtree, its leftmost node. Otherwise climb parents until you
//         come up from a LEFT child; that parent is next (None if you reach the root).
// erase:  write a helper transplant(u, v) that puts subtree v where u was (in u's parent,
//         or as the root, and sets v's parent). Then three cases: no left child, no right
//         child, two children (the successor y = leftmost of the right subtree takes z's
//         place; if y is not z's direct child, first transplant y by its right child).
//         Move nodes, never copy region data. Finally reset z's links to Links::default().

impl MemoryMap {
    /// The region with the lowest base.
    pub fn first(&self) -> Option<RegionId> {
        todo!("first")
    }

    /// In-order successor: the region with the next higher base.
    pub fn next(&self, n: RegionId) -> Option<RegionId> {
        todo!("next")
    }

    /// Take region z out of the tree. Its id stays valid and it can be inserted again.
    pub fn erase(&mut self, z: RegionId) {
        todo!("erase")
    }
}
