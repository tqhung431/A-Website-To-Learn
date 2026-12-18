use crate::{InsertError, MemoryMap, RegionId};

impl MemoryMap {
    /// Put region id into the tree, unless it is empty, wraps past 2^64, or overlaps.
    pub fn insert(&mut self, id: RegionId) -> Result<(), InsertError> {
        let r = &self.regions[id.0];
        if r.size == 0 || r.base.checked_add(r.size - 1).is_none() {
            return Err(InsertError::Invalid);
        }
        let (base, last) = (r.base, r.last());
        let (mut parent, mut go_left, mut cur) = (None, false, self.root);

        while let Some(c) = cur {
            let cr = &self.regions[c.0];
            parent = Some(c);
            if last < cr.base {
                (go_left, cur) = (true, self.links[c.0].left);
            } else if base > cr.last() {
                (go_left, cur) = (false, self.links[c.0].right);
            } else {
                // Disjoint regions sorted by base: anything that is neither fully left
                // nor fully right of cur overlaps cur.
                return Err(InsertError::Overlap(c));
            }
        }
        self.link_node(id, parent, go_left);
        Ok(())
    }

    /// The region that contains addr.
    pub fn find(&self, addr: u64) -> Option<RegionId> {
        let mut n = self.root;
        while let Some(c) = n {
            let r = &self.regions[c.0];
            if addr < r.base {
                n = self.links[c.0].left;
            } else if addr > r.last() {
                n = self.links[c.0].right;
            } else {
                return Some(c);
            }
        }
        None
    }
}
