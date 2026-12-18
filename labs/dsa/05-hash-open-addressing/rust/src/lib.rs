//! Lab 3.1: a fixed-capacity hash map with open addressing (linear probing) and tombstones.
//! The map does not allocate: it borrows a slice of slots from the caller (a static array on
//! firmware). You edit src/open_map.rs: `find`, `put`, `get`, `erase`.

// The starter leaves given helpers unused until you write the TODOs.
#![cfg_attr(not(feature = "sol"), allow(dead_code))]

#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub enum SlotState {
    #[default]
    Empty,
    Used,
    Deleted, // a tombstone: the search goes on past it
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct Slot {
    pub key: u32,
    pub value: u32,
    pub state: SlotState,
}

/// A hash function: key and table size 2^bits -> slot index in 0..2^bits.
pub type HashFn = fn(key: u32, bits: u32) -> u32;

pub fn hash_identity(key: u32, bits: u32) -> u32 {
    key & ((1 << bits) - 1)
}

const GOLDEN_RATIO_32: u32 = 0x61C8_8647; // 2^32 / phi, as in include/linux/hash.h

pub fn hash_golden(key: u32, bits: u32) -> u32 {
    // Multiply, then keep the HIGH bits: they depend on every bit of the key.
    key.wrapping_mul(GOLDEN_RATIO_32) >> (32 - bits)
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct BadCapacity;

pub struct OpenMap<'a> {
    slots: &'a mut [Slot],
    cap: u32,  // a power of two
    bits: u32, // cap == 1 << bits
    used: u32,
    deleted: u32,
    max_used: u32, // load limit: 3/4 of cap
    hash: HashFn,
}

/// What one walk along the probe sequence of a key found.
#[derive(Debug, Default)]
struct Found {
    at: Option<u32>,            // the used slot holding the key
    first_deleted: Option<u32>, // the first tombstone on the way
    empty: Option<u32>,         // the empty slot that ended the walk
}

impl<'a> OpenMap<'a> {
    /// A map over `slots` (cleared here): 4 ..= 2^24 slots, a power of two.
    pub fn new(slots: &'a mut [Slot], hash: HashFn) -> Result<Self, BadCapacity> {
        let n = slots.len();
        if !(4..=1 << 24).contains(&n) || !n.is_power_of_two() {
            return Err(BadCapacity);
        }
        slots.fill(Slot::default());
        let cap = n as u32;
        Ok(OpenMap { slots, cap, bits: cap.trailing_zeros(), used: 0, deleted: 0, max_used: cap / 4 * 3, hash })
    }

    pub fn used(&self) -> u32 {
        self.used
    }

    pub fn deleted(&self) -> u32 {
        self.deleted
    }

    pub fn max_used(&self) -> u32 {
        self.max_used
    }

    /// Read-only view of the table, for the tests.
    pub fn slots(&self) -> &[Slot] {
        self.slots
    }

    /// Number of slots a lookup of `key` reads.
    pub fn probes(&self, key: u32) -> u32 {
        let mut i = (self.hash)(key, self.bits);
        let mut n = 0;
        while n < self.cap {
            let s = &self.slots[i as usize];
            n += 1;
            if s.state == SlotState::Empty || (s.state == SlotState::Used && s.key == key) {
                break;
            }
            i = (i + 1) & (self.cap - 1);
        }
        n
    }
}

#[cfg(not(feature = "sol"))]
#[allow(unused_variables, unused_imports, unused_mut, dead_code)]
mod open_map;
#[cfg(feature = "sol")]
#[path = "../solution/open_map.rs"]
mod open_map;
