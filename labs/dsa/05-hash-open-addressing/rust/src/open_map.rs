use crate::{Found, OpenMap, Slot, SlotState};

// TODO (Lab 3.1). All three operations walk the same probe sequence, so write it once in
// find():
//     let mut i = (self.hash)(key, self.bits);
//     for _ in 0..self.cap { ...; i = (i + 1) & (self.cap - 1); }
// Empty: stop, the key is not there (remember the slot). Deleted: remember the FIRST one and
// go on. Used with the same key: found. The 0..cap bound matters: a table of only Used and
// Deleted slots has no Empty slot to stop at.
//
// put:   update in place if found; else refuse when used == max_used; else reuse the first
//        tombstone (deleted -= 1) or take the empty slot.
// erase: mark Deleted, never Empty.

impl OpenMap<'_> {
    fn find(&self, key: u32) -> Found {
        todo!("find")
    }

    /// Insert or update. false if the key is new and the table is at its load limit.
    pub fn put(&mut self, key: u32, value: u32) -> bool {
        todo!("put")
    }

    pub fn get(&self, key: u32) -> Option<u32> {
        todo!("get")
    }

    pub fn erase(&mut self, key: u32) -> bool {
        todo!("erase")
    }
}
