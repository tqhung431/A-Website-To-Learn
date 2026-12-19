use std::cell::Cell;

use dsa_sort_algorithms::{hsort, isort, msort};
use labtest::Rng;

#[derive(Clone, Copy, PartialEq)]
enum Algo {
    Insertion,
    Merge,
    Heap,
}

fn run_sort<T: Default, F: FnMut(&T, &T) -> bool>(algo: Algo, a: &mut [T], less: F) {
    match algo {
        Algo::Insertion => isort(a, less),
        Algo::Merge => {
            let mut buf: Vec<T> = (0..a.len()).map(|_| T::default()).collect();
            msort(a, &mut buf, less)
        }
        Algo::Heap => hsort(a, less),
    }
}

/// Sort each pattern and compare against slice::sort.
fn check_patterns(algo: Algo, maxn: usize, rng: &mut Rng) {
    for n in [0usize, 1, 2, 3, 7, 64, 1000, 4097] {
        if n > maxn {
            continue;
        }
        for pat in 0..5 {
            let mut a: Vec<u32> = (0..n)
                .map(|i| match pat {
                    0 => rng.next_u32(),                          // random
                    1 => i as u32,                                // sorted
                    2 => (n - i) as u32,                          // reversed
                    3 => 42,                                      // all equal
                    _ => (if i < n / 2 { i } else { n - i }) as u32, // organ pipe
                })
                .collect();
            let mut want = a.clone();
            want.sort();
            run_sort(algo, &mut a, |x, y| x < y);
            assert!(a == want, "n = {n}, pattern {pat}");
        }
    }
}

#[derive(Default, Clone, Copy)]
struct Rec {
    key: u8,  // only 10 distinct keys: lots of ties
    seq: u32, // original position
}

fn stable(algo: Algo, rng: &mut Rng) -> bool {
    let mut r: Vec<Rec> = (0..2000).map(|i| Rec { key: rng.below(10) as u8, seq: i }).collect();
    run_sort(algo, &mut r, |x, y| x.key < y.key);
    r.windows(2).all(|w| w[0].key < w[1].key || (w[0].key == w[1].key && w[0].seq < w[1].seq))
}

/// Strings and boxes own heap memory and are not Copy: the sorts must move them.
fn strings_and_boxes(algo: Algo, rng: &mut Rng) {
    let mut s: Vec<String> = (0..300).map(|_| format!("a string on the heap #{}", rng.below(1000))).collect();
    let mut want = s.clone();
    want.sort();
    run_sort(algo, &mut s, |x, y| x < y);
    assert_eq!(s, want);
    let mut b: Vec<Box<i32>> = (0..300).map(|_| Box::new(rng.below(1000) as i32)).collect();
    run_sort(algo, &mut b, |x, y| **x < **y);
    assert!(b.windows(2).all(|w| w[0] <= w[1]));
}

#[test]
fn insertion_sort() {
    let mut rng = Rng::new(31);
    check_patterns(Algo::Insertion, 1000, &mut rng);
    assert!(stable(Algo::Insertion, &mut rng));
    strings_and_boxes(Algo::Insertion, &mut rng);
    let mut a: Vec<u32> = (0..1000).collect();
    let ncmp = Cell::new(0);
    isort(&mut a, |x, y| {
        ncmp.set(ncmp.get() + 1);
        x < y
    });
    assert_eq!(ncmp.get(), 999); // already sorted: one comparison per element
}

#[test]
fn merge_sort() {
    let mut rng = Rng::new(37);
    check_patterns(Algo::Merge, usize::MAX, &mut rng);
    assert!(stable(Algo::Merge, &mut rng));
    strings_and_boxes(Algo::Merge, &mut rng);
    let mut a: Vec<u32> = (0..1 << 16).map(|_| rng.next_u32()).collect();
    let mut buf = vec![0u32; 1 << 16];
    let ncmp = Cell::new(0u64);
    msort(&mut a, &mut buf, |x, y| {
        ncmp.set(ncmp.get() + 1);
        x < y
    });
    assert!(a.windows(2).all(|w| w[0] <= w[1]));
    assert!(ncmp.get() > 0 && ncmp.get() <= (1 << 16) * 16, "{} comparisons", ncmp.get()); // n log2 n
}

#[test]
fn heap_sort() {
    let mut rng = Rng::new(41);
    check_patterns(Algo::Heap, usize::MAX, &mut rng);
    strings_and_boxes(Algo::Heap, &mut rng);
    for pat in 0..2 {
        let mut a: Vec<u32> = (0..1u32 << 16).map(|i| if pat == 1 { i } else { rng.next_u32() }).collect();
        let ncmp = Cell::new(0u64);
        hsort(&mut a, |x, y| {
            ncmp.set(ncmp.get() + 1);
            x < y
        });
        assert!(a.windows(2).all(|w| w[0] <= w[1]));
        // 2 n log2 n: two compares per level, and no worst case, unlike quicksort
        assert!(ncmp.get() > 0 && ncmp.get() <= 2 * (1 << 16) * 16);
    }
}

/// The library sorts and heaps are what you write here, so sorts.rs may not use them.
#[test]
fn no_library_sort() {
    #[cfg(not(feature = "sol"))]
    let src = include_str!("../src/sorts.rs");
    #[cfg(feature = "sol")]
    let src = include_str!("../solution/sorts.rs");
    for (n, line) in src.lines().enumerate() {
        let code = line.split("//").next().unwrap();
        for banned in [".sort", "::sort", "sort_by", "sort_unstable", "select_nth", "BinaryHeap"] {
            assert!(!code.contains(banned), "sorts.rs line {}: {banned} is the library's sort", n + 1);
        }
    }
}
