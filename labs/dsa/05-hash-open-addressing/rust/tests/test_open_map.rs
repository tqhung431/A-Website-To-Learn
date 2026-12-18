use dsa_hash_open_addressing::{hash_golden, hash_identity, BadCapacity, OpenMap, Slot, SlotState};
use labtest::Rng;

fn slots<const N: usize>() -> [Slot; N] {
    [Slot::default(); N]
}

#[test]
fn new_checks_capacity() {
    let mut s = slots::<12>();
    assert!(matches!(OpenMap::new(&mut s, hash_golden), Err(BadCapacity))); // not a power of two
    assert!(matches!(OpenMap::new(&mut s[..2], hash_golden), Err(BadCapacity)));
}

#[test]
fn put_get_update() {
    let mut s = slots::<256>();
    let mut m = OpenMap::new(&mut s, hash_golden).unwrap();
    assert_eq!(m.get(42), None);
    assert!(m.put(42, 1));
    assert!(m.put(7, 2));
    assert_eq!(m.get(42), Some(1));
    assert!(m.put(42, 99)); // update, not a second entry
    assert_eq!(m.get(42), Some(99));
    assert_eq!(m.used(), 2);
    assert_eq!(m.get(7), Some(2));
}

#[test]
fn any_key_value_is_allowed() {
    let mut s = slots::<256>();
    let mut m = OpenMap::new(&mut s, hash_golden).unwrap();
    assert_eq!(m.get(0), None); // empty slots hold key 0: must not match
    assert!(m.put(0, 10));
    assert!(m.put(u32::MAX, 20));
    assert_eq!(m.get(0), Some(10));
    assert_eq!(m.get(u32::MAX), Some(20));
}

/// With hash_identity and 16 slots, keys 3, 19, 35 all start at slot 3.
#[test]
fn collisions_and_tombstones() {
    let mut s = slots::<16>();
    let mut m = OpenMap::new(&mut s, hash_identity).unwrap();
    assert!(m.put(3, 30) && m.put(19, 190) && m.put(35, 350));
    let t = m.slots();
    assert_eq!((t[3].key, t[4].key, t[5].key), (3, 19, 35));

    assert!(m.erase(19));
    assert_eq!(m.slots()[4].state, SlotState::Deleted);
    assert_eq!(m.get(19), None);
    assert_eq!(m.get(35), Some(350)); // found PAST the tombstone
    assert!(!m.erase(19));
    assert_eq!((m.used(), m.deleted()), (2, 1));

    assert!(m.put(51, 510)); // a new key reuses the tombstone at 4
    assert_eq!((m.slots()[4].state, m.slots()[4].key), (SlotState::Used, 51));
    assert_eq!(m.deleted(), 0);
    assert!(m.put(35, 351)); // an update must not create a duplicate
    assert_eq!(m.used(), 3);
    assert_eq!(m.get(35), Some(351));
}

#[test]
fn probe_wraps_around_the_end() {
    let mut s = slots::<8>();
    let mut m = OpenMap::new(&mut s, hash_identity).unwrap();
    assert!(m.put(7, 1)); // slot 7
    assert!(m.put(15, 2)); // slot 7 taken: wraps to slot 0
    assert_eq!((m.slots()[0].state, m.slots()[0].key), (SlotState::Used, 15));
    assert_eq!(m.get(15), Some(2));
}

#[test]
fn load_limit() {
    let mut s = slots::<16>();
    let mut m = OpenMap::new(&mut s, hash_golden).unwrap();
    assert_eq!(m.max_used(), 12);
    for k in 0..12 {
        assert!(m.put(k * 1000, k));
    }
    assert!(!m.put(5, 5));
    assert!(m.put(0, 77)); // updating an existing key still works
    assert!(m.erase(3000));
    assert!(m.put(5, 5)); // room again
}

/// Lookups must terminate even if only tombstones and used slots remain.
#[test]
fn table_without_empty_slots() {
    let mut s = slots::<4>();
    let mut m = OpenMap::new(&mut s, hash_identity).unwrap();
    for k in 0..3 {
        m.put(k, k);
    }
    m.erase(0);
    m.put(3, 3); // goes to slot 3: now no empty slot at all
    assert_eq!(m.get(0), None);
    assert_eq!(m.get(4), None);
    assert!(m.probes(4) <= 4);
}

/// Random operations checked against a plain array "model".
#[test]
fn matches_reference_model() {
    const KEYS: usize = 300;
    let mut s = slots::<256>();
    let mut m = OpenMap::new(&mut s, hash_golden).unwrap();
    let mut model: [Option<u32>; KEYS] = [None; KEYS];
    let mut rng = Rng::new(7);

    for _ in 0..100_000 {
        let k = rng.below(KEYS as u64) as usize;
        let (key, v) = (k as u32 * 64, rng.next_u32());
        match rng.below(3) {
            0 => {
                if m.put(key, v) {
                    model[k] = Some(v);
                } else {
                    assert!(model[k].is_none(), "put refused an existing key {key}");
                }
            }
            1 => {
                assert_eq!(m.erase(key), model[k].is_some(), "erase({key})");
                model[k] = None;
            }
            _ => assert_eq!(m.get(key), model[k], "get({key})"),
        }
    }
    assert!(m.used() <= m.max_used());
}

#[test]
fn golden_hash_spreads_aligned_keys() {
    let mut s = slots::<256>();
    let mut m = OpenMap::new(&mut s, hash_golden).unwrap();
    for k in 0..128 {
        m.put(k * 64, k); // keys 0, 64, 128, ...: like aligned addresses
    }
    assert_eq!(m.used(), 128);
    let total: u32 = (0..128).map(|k| m.probes(k * 64)).sum();
    assert!(total < 128 * 2, "{total} probes: fewer than 2 per key expected");
}
