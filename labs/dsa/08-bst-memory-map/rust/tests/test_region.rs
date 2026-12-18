use dsa_bst_memory_map::{InsertError, Links, MemoryMap, RegionId};
use labtest::Rng;

/// In-order walk: Some(count) if bases strictly increase and regions do not overlap.
fn sorted_and_disjoint(m: &MemoryMap) -> Option<usize> {
    let (mut n, mut prev, mut p) = (0, None::<RegionId>, m.first());
    while let Some(id) = p {
        if let Some(q) = prev {
            if m.region(id).base <= m.region(q).last() {
                return None;
            }
        }
        n += 1;
        if n > 100_000 {
            return None;
        }
        prev = Some(id);
        p = m.next(id);
    }
    Some(n)
}

fn shuffle<T>(v: &mut [T], rng: &mut Rng) {
    for i in (1..v.len()).rev() {
        v.swap(i, rng.below(i as u64 + 1) as usize);
    }
}

#[test]
fn insert_and_find() {
    let mut m = MemoryMap::new();
    let a = m.add_region(0x1000, 0x100, "a");
    let b = m.add_region(0x3000, 0x1000, "b");
    let c = m.add_region(0x2000, 0x10, "c");
    for id in [a, b, c] {
        assert_eq!(m.insert(id), Ok(()));
    }
    assert_eq!(m.find(0x1000), Some(a)); // first byte
    assert_eq!(m.find(0x10ff), Some(a)); // last byte
    assert_eq!(m.find(0x1100), None); // one past the end
    assert_eq!(m.find(0x200f), Some(c));
    assert_eq!(m.find(0x3800), Some(b));
    assert_eq!(m.find(0), None);
    assert_eq!(m.find(u64::MAX), None);
    assert_eq!(m.check_links(), Some(3));
}

#[test]
fn rejects_overlaps_and_bad_sizes() {
    let mut m = MemoryMap::new();
    let a = m.add_region(0x1000, 0x1000, "a"); // [0x1000, 0x1fff]
    assert_eq!(m.insert(a), Ok(()));
    for (base, size) in [
        (0x1000, 0x1000), // same
        (0x0800, 0x0900), // sticks out left
        (0x1fff, 0x10),   // sticks out right
        (0x0f00, 0x101),  // shares one byte
        (0x1400, 0x10),   // inside
        (0x0, 0x10000),   // around
    ] {
        let id = m.add_region(base, size, "x");
        assert_eq!(m.insert(id), Err(InsertError::Overlap(a)), "{base:#x}+{size:#x}");
    }
    let before = m.add_region(0x0, 0x1000, "before"); // touching: fine
    let after = m.add_region(0x2000, 0x1000, "after");
    assert_eq!(m.insert(before), Ok(()));
    assert_eq!(m.insert(after), Ok(()));
    let empty = m.add_region(0x9000, 0, "empty");
    let wraps = m.add_region(u64::MAX - 0xfff, 0x2000, "wraps");
    assert_eq!(m.insert(empty), Err(InsertError::Invalid));
    assert_eq!(m.insert(wraps), Err(InsertError::Invalid));
    let top = m.add_region(u64::MAX - 0xfff, 0x1000, "top"); // ends exactly at 2^64
    assert_eq!(m.insert(top), Ok(()));
    assert_eq!(m.find(u64::MAX), Some(top));
    assert_eq!(m.check_links(), Some(4));
}

#[test]
fn in_order_iteration() {
    let mut m = MemoryMap::new();
    let mut ids: Vec<RegionId> = (0..100).map(|i| m.add_region(i * 0x100, 0x80, "r")).collect();
    shuffle(&mut ids, &mut Rng::new(3)); // inserted in shuffled order
    for id in ids {
        m.insert(id).unwrap();
    }
    assert_eq!(m.first().map(|f| m.region(f).base), Some(0));
    assert_eq!(sorted_and_disjoint(&m), Some(100));
}

/// Tree built from bases 50, 30, 70, 20, 40, 60, 80, 65 (x 0x100):
///
///              50
///          30       70
///        20  40   60   80
///                   65
#[test]
fn erase_all_cases() {
    let mut m = MemoryMap::new();
    let r: Vec<RegionId> = [50, 30, 70, 20, 40, 60, 80, 65].iter().map(|&b| m.add_region(b * 0x100, 0x10, "r")).collect();
    for &id in &r {
        m.insert(id).unwrap();
    }
    assert_eq!(m.check_links(), Some(8));

    m.erase(r[3]); // 20: leaf
    assert_eq!(m.links(r[3]), Links::default());
    assert_eq!(m.check_links(), Some(7));
    m.erase(r[5]); // 60: only a right child (65)
    assert_eq!(m.check_links(), Some(6));
    assert_eq!(m.links(r[2]).left, Some(r[7]));
    m.erase(r[2]); // 70: two children, successor 80 is its direct child
    assert_eq!(m.check_links(), Some(5));
    m.erase(r[0]); // 50: the root, two children, successor 65 is deeper
    assert_eq!(m.check_links(), Some(4));
    assert_eq!(m.root(), Some(r[7])); // 65 moved up: the node, not a copy of its key
    assert_eq!(sorted_and_disjoint(&m), Some(4));
    assert_eq!(m.find(50 * 0x100), None);
    assert_eq!(m.find(65 * 0x100), Some(r[7]));
    assert_eq!(m.find(80 * 0x100), Some(r[6]));
    for &id in &r {
        if m.is_linked(id) {
            m.erase(id); // erase the rest
        }
    }
    assert_eq!(m.root(), None);
}

/// Random insert / erase / find in a small address space, against a plain array.
#[test]
fn matches_reference_model() {
    const N: usize = 128;
    const SPACE: u64 = 1 << 16;
    let mut m = MemoryMap::new();
    let ids: Vec<RegionId> = (0..N).map(|_| m.add_region(0, 1, "r")).collect();
    let mut inside = [false; N];
    let mut rng = Rng::new(5);

    for op in 0..60_000 {
        let i = rng.below(N as u64) as usize;
        let k = rng.below(3);
        if k == 0 && !inside[i] {
            m.set_range(ids[i], rng.below(SPACE), 1 + rng.below(512));
            let (b, l) = (m.region(ids[i]).base, m.region(ids[i]).last());
            let clash = (0..N).any(|j| inside[j] && b <= m.region(ids[j]).last() && m.region(ids[j]).base <= l);
            let got = m.insert(ids[i]);
            assert_eq!(got.is_err(), clash, "op {op}");
            inside[i] = got.is_ok();
        } else if k == 1 && inside[i] {
            m.erase(ids[i]);
            inside[i] = false;
        } else {
            let addr = rng.below(SPACE);
            let want = (0..N).find(|&j| inside[j] && addr >= m.region(ids[j]).base && addr <= m.region(ids[j]).last());
            assert_eq!(m.find(addr), want.map(|j| ids[j]), "op {op}");
        }
        if k == 1 || op % 64 == 0 {
            let cnt = inside.iter().filter(|&&x| x).count();
            assert_eq!(m.check_links(), Some(cnt), "links broken after op {op}");
            assert_eq!(sorted_and_disjoint(&m), Some(cnt), "order broken after op {op}");
        }
    }
}

/// A plain BST has no balancing: sorted input makes it a linked list.
#[test]
fn sorted_input_degenerates() {
    let mut rng = Rng::new(9);
    let mut asc = MemoryMap::new();
    for i in 0..512u64 {
        let id = asc.add_region(i << 12, 0x1000, "a");
        asc.insert(id).unwrap();
    }
    let mut rnd = MemoryMap::new();
    let mut ids: Vec<RegionId> =
        (0..512u64).map(|i| rnd.add_region(((rng.next_u64() & 0x7fff_ffff) << 12) | (i << 44), 0x1000, "r")).collect();
    shuffle(&mut ids, &mut rng);
    for id in ids {
        rnd.insert(id).unwrap();
    }
    assert_eq!(asc.height(), 512);
    let h = rnd.height();
    assert!((10..40).contains(&h), "random order height {h}"); // about 2-3x log2(512)
}
