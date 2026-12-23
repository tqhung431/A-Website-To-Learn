//! Lab 8.1, reference solution.

use crate::{Cache, Slot, SHARDS};

impl<F: Fn(u64) -> Option<i64> + Sync> Cache<F> {
    pub fn get(&self, key: u64) -> Option<i64> {
        let shard = &self.shards[key as usize % SHARDS];
        let mut map = shard.map.lock().unwrap();
        loop {
            match map.get(&key) {
                Some(Slot::Ready(v)) => return Some(*v),
                Some(Slot::Loading) => map = shard.loaded.wait(map).unwrap(),
                None => {
                    map.insert(key, Slot::Loading);
                    drop(map); // no lock held while loading
                    let v = (self.load)(key);
                    let mut map = shard.map.lock().unwrap();
                    match v {
                        Some(x) => map.insert(key, Slot::Ready(x)),
                        None => map.remove(&key),
                    };
                    shard.loaded.notify_all();
                    return v;
                }
            }
        }
    }
}
