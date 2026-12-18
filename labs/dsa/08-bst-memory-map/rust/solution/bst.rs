use crate::{Links, MemoryMap, RegionId};

impl MemoryMap {
    fn leftmost(&self, mut n: RegionId) -> RegionId {
        while let Some(l) = self.links[n.0].left {
            n = l;
        }
        n
    }

    /// The region with the lowest base.
    pub fn first(&self) -> Option<RegionId> {
        self.root.map(|r| self.leftmost(r))
    }

    /// In-order successor: the region with the next higher base.
    pub fn next(&self, n: RegionId) -> Option<RegionId> {
        if let Some(r) = self.links[n.0].right {
            return Some(self.leftmost(r));
        }
        // No right subtree: climb until we come up from a LEFT child.
        let mut n = n;
        while let Some(p) = self.links[n.0].parent {
            if self.links[p.0].right != Some(n) {
                return Some(p);
            }
            n = p;
        }
        None
    }

    /// Replace subtree u by subtree v in u's parent (or as the root).
    fn transplant(&mut self, u: RegionId, v: Option<RegionId>) {
        let up = self.links[u.0].parent;
        match up {
            None => self.root = v,
            Some(p) if self.links[p.0].left == Some(u) => self.links[p.0].left = v,
            Some(p) => self.links[p.0].right = v,
        }
        if let Some(v) = v {
            self.links[v.0].parent = up;
        }
    }

    /// Take region z out of the tree. Its id stays valid and it can be inserted again.
    pub fn erase(&mut self, z: RegionId) {
        let Links { left, right, .. } = self.links[z.0];
        match (left, right) {
            (None, r) => self.transplant(z, r),
            (l, None) => self.transplant(z, l),
            (Some(l), Some(r)) => {
                // Two children: the successor y (leftmost of the right subtree) takes z's
                // place. Move the NODE, never copy keys: callers hold ids of regions.
                let y = self.leftmost(r);
                if self.links[y.0].parent != Some(z) {
                    let yr = self.links[y.0].right;
                    self.transplant(y, yr);
                    self.links[y.0].right = Some(r);
                    self.links[r.0].parent = Some(y);
                }
                self.transplant(z, Some(y));
                self.links[y.0].left = Some(l);
                self.links[l.0].parent = Some(y);
            }
        }
        self.links[z.0] = Links::default();
    }
}
