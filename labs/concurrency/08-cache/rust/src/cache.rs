//! Lab 8.1. The starter caches nothing: it calls the loader on every request.

use crate::{Cache, Slot, SHARDS};

impl<F: Fn(u64) -> Option<i64> + Sync> Cache<F> {
    /// The value for `key`, or None if the load failed.
    pub fn get(&self, key: u64) -> Option<i64> {
        // TODO. let shard = &self.shards[key as usize % SHARDS];
        //       let mut map = shard.map.lock().unwrap();
        //       loop {
        //           match map.get(&key) {
        //               Some(Slot::Ready(v)) => return Some(*v),
        //               Some(Slot::Loading) => map = shard.loaded.wait(map).unwrap(), // look again
        //               None => {
        //                   map.insert(key, Slot::Loading);
        //                   drop(map);                         // unlock before loading
        //                   let v = (self.load)(key);
        //                   let mut map = shard.map.lock().unwrap();
        //                   match v { Some(x) => insert Ready(x), None => remove(&key) }
        //                   shard.loaded.notify_all();
        //                   return v;
        //               }
        //           }
        //       }
        // The borrow checker helps here: `map.get` borrows the guard, so you cannot keep
        // the slot across the unlock even by accident (the C version can, and crashes).
        (self.load)(key)
    }
}
