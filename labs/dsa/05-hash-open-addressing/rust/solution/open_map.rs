use crate::{Found, OpenMap, Slot, SlotState};

impl OpenMap<'_> {
    /// One walk along the probe sequence; at most cap slots, so it ends even when the table
    /// has no empty slot left.
    fn find(&self, key: u32) -> Found {
        let mut f = Found::default();
        let mut i = (self.hash)(key, self.bits);

        for _ in 0..self.cap {
            let s = &self.slots[i as usize];
            match s.state {
                SlotState::Empty => {
                    f.empty = Some(i);
                    return f;
                }
                SlotState::Deleted => {
                    f.first_deleted.get_or_insert(i); // the key may live past a tombstone
                }
                SlotState::Used if s.key == key => {
                    f.at = Some(i);
                    return f;
                }
                SlotState::Used => {}
            }
            i = (i + 1) & (self.cap - 1);
        }
        f // walked the whole table: no empty slot left
    }

    /// Insert or update. false if the key is new and the table is at its load limit.
    pub fn put(&mut self, key: u32, value: u32) -> bool {
        let f = self.find(key);

        if let Some(at) = f.at {
            self.slots[at as usize].value = value;
            return true;
        }
        if self.used == self.max_used {
            return false;
        }
        let i = if let Some(d) = f.first_deleted {
            self.deleted -= 1; // reuse a tombstone: shortens future searches
            d
        } else if let Some(e) = f.empty {
            e
        } else {
            return false; // cannot happen while used < max_used < cap
        };
        self.slots[i as usize] = Slot { key, value, state: SlotState::Used };
        self.used += 1;
        true
    }

    pub fn get(&self, key: u32) -> Option<u32> {
        self.find(key).at.map(|i| self.slots[i as usize].value)
    }

    pub fn erase(&mut self, key: u32) -> bool {
        match self.find(key).at {
            Some(i) => {
                self.slots[i as usize].state = SlotState::Deleted; // not Empty: keep later keys reachable
                self.used -= 1;
                self.deleted += 1;
                true
            }
            None => false,
        }
    }
}
