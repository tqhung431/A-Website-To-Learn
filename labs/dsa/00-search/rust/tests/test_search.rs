use dsa_search::{binary_search, linear_search};
use labtest::Rng;

const SORTED: [i32; 8] = [-7, -2, 0, 3, 3, 8, 15, 42];

#[test]
fn linear_finds_every_element() {
    for x in SORTED {
        let i = linear_search(&SORTED, x).expect("present");
        assert_eq!(SORTED[i], x);
    }
    assert_eq!(linear_search(&SORTED, 5), None);
}

#[test]
fn binary_finds_every_element() {
    for x in SORTED {
        let i = binary_search(&SORTED, x).expect("present");
        assert_eq!(SORTED[i], x);
    }
}

#[test]
fn binary_missing_keys() {
    // below the first, between elements, above the last
    assert_eq!(binary_search(&SORTED, -100), None);
    assert_eq!(binary_search(&SORTED, 1), None);
    assert_eq!(binary_search(&SORTED, 100), None);
}

#[test]
fn binary_edge_sizes() {
    assert_eq!(binary_search(&[], 9), None); // an empty slice must not be read
    assert_eq!(binary_search(&[9], 9), Some(0));
    assert_eq!(binary_search(&[9], 8), None);
}

#[test]
fn binary_matches_linear_on_random_data() {
    let mut rng = Rng::new(1);
    let mut a = vec![rng.below(10) as i32];
    for _ in 1..1000 {
        let next = a.last().unwrap() + 1 + rng.below(5) as i32; // strictly increasing
        a.push(next);
    }
    for key in -5..a.last().unwrap() + 5 {
        assert_eq!(binary_search(&a, key), linear_search(&a, key), "key {key}");
    }
}
