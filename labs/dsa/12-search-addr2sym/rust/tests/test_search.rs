use std::cell::Cell;
use std::cmp::Ordering;
use std::ptr;

use dsa_search_addr2sym::{partition_point, sym_cmp, sym_lookup, symtab_load, Sym};
use labtest::Rng;

fn sym(addr: u64, name: &str) -> Sym {
    Sym { addr, kind: 'T', name: name.to_string() }
}

/// true for i < k. A correct search needs at most 65 calls; after 200 it has gone wrong,
/// so answer false from then on: hi shrinks and the loop ends instead of hanging the test.
fn search_below(n: usize, k: usize) -> (usize, u32) {
    let calls = Cell::new(0);
    let got = partition_point(n, |i| {
        calls.set(calls.get() + 1);
        calls.get() <= 200 && i < k
    });
    (got, calls.get())
}

#[test]
fn partition_point_small() {
    for n in 0..20 {
        for k in 0..=n {
            assert_eq!(search_below(n, k).0, k, "n {n} k {k}");
        }
    }
}

/// A "virtual array" of almost usize::MAX elements: only the predicate exists.
#[test]
fn partition_point_huge_n() {
    let n = usize::MAX - 3;
    for k in [0, 1, usize::MAX / 2, usize::MAX / 2 + 7, n - 1, n] {
        let (got, calls) = search_below(n, k);
        assert_eq!(got, k);
        assert!(calls <= 65, "{calls} calls"); // log2(2^64) + 1
    }
}

#[test]
fn sym_cmp_orders_64bit_addresses() {
    let (a, b) = (sym(0x1000, "low"), sym(0xffff_8000_0800_0000, "high"));
    let c = sym(0x1_0000_1000, "above_4g"); // differs from a by 2^32
    let d = sym(0xffff_8000_0800_0000, "alias");
    assert_eq!(sym_cmp(&a, &b), Ordering::Less);
    assert_eq!(sym_cmp(&b, &a), Ordering::Greater);
    assert_eq!(sym_cmp(&a, &c), Ordering::Less);
    assert_eq!(sym_cmp(&d, &b), Ordering::Less); // same address: "alias" < "high"
    assert_eq!(sym_cmp(&b, &b), Ordering::Equal);
}

#[test]
fn lookup_edges() {
    let s = [sym(0x1000, "first"), sym(0x1040, "__memcpy"), sym(0x1040, "memcpy"), sym(0x1100, "last")];
    assert!(sym_lookup(&s, 0x0fff).is_none());
    let r = sym_lookup(&s, 0x1000).unwrap();
    assert!(ptr::eq(r.sym, &s[0]) && r.offset == 0 && r.size == 0x40);
    let r = sym_lookup(&s, 0x103f).unwrap();
    assert!(ptr::eq(r.sym, &s[0]) && r.offset == 0x3f);
    let r = sym_lookup(&s, 0x1044).unwrap();
    assert!(ptr::eq(r.sym, &s[1]), "the first name at that address"); // not the alias
    assert_eq!((r.offset, r.size), (4, 0xc0));
    let r = sym_lookup(&s, 0x1180).unwrap();
    assert!(ptr::eq(r.sym, &s[3]) && r.offset == 0x80 && r.size == 0); // last: size unknown
    assert!(sym_lookup(&s[..0], 0x1000).is_none());
}

#[test]
fn sample_system_map() {
    let mut t = symtab_load(&std::fs::read_to_string("../samples/System.map").unwrap());
    assert_eq!(t.len(), 53); // the two data symbols are skipped
    t.sort_by(sym_cmp);
    assert!(t.windows(2).all(|w| w[0].addr <= w[1].addr));
    let r = sym_lookup(&t, 0xffff_8000_0800_231c).unwrap(); // pc from samples/oops.txt
    assert_eq!((r.sym.name.as_str(), r.offset, r.size), ("mydrv_read_reg", 0x1c, 0x2c0));
    assert_eq!(sym_lookup(&t, 0xffff_8000_0800_0b40).unwrap().sym.name, "__memcpy");
}

/// Random tables against a linear scan.
#[test]
fn matches_linear_scan() {
    const BASE: u64 = 0xffff_8000_0800_0000;
    let mut rng = Rng::new(37);
    let mut s: Vec<Sym> = (0..5000).map(|_| sym(BASE + rng.below(200_000) * 4, &format!("f{}", rng.below(1000)))).collect();
    s.sort_by(sym_cmp);
    for _ in 0..20_000 {
        let a = BASE + rng.below(820_000) - 1000;
        // largest address <= a; first among equals
        let want = s.iter().filter(|x| x.addr <= a).fold(None::<&Sym>, |w, x| match w {
            Some(w) if x.addr <= w.addr => Some(w),
            _ => Some(x),
        });
        let r = sym_lookup(&s, a);
        assert_eq!(r.is_some(), want.is_some(), "address {a:#x}");
        if let (Some(r), Some(w)) = (r, want) {
            let size = s.iter().find(|x| x.addr > w.addr).map_or(0, |x| x.addr - w.addr);
            assert!(ptr::eq(r.sym, w) && r.offset == a - w.addr && r.size == size, "address {a:#x}");
        }
    }
}
