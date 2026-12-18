use crate::{InsertError, MemoryMap, RegionId};

// TODO (Lab 4.2). Compare with the LAST byte (Region::last), never base + size.
//
// insert: Invalid if size == 0 or base + (size - 1) overflows (u64::checked_add).
//   Walk down from the root: go left if r ends before cur starts (last < cur.base), right if
//   r starts after cur ends (base > cur.last()), otherwise Err(Overlap(cur)). At the empty
//   spot, self.link_node(id, parent, went_left) hooks it in.
// find:   the same walk with a single address.

impl MemoryMap {
    /// Put region id into the tree, unless it is empty, wraps past 2^64, or overlaps.
    pub fn insert(&mut self, id: RegionId) -> Result<(), InsertError> {
        todo!("insert")
    }

    /// The region that contains addr.
    pub fn find(&self, addr: u64) -> Option<RegionId> {
        todo!("find")
    }
}
