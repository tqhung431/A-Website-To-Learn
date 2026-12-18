use std::rc::Rc;

use dsa_dynamic_array::{DynArray, VecError};

fn contents<T: Clone>(v: &DynArray<T>) -> Vec<T> {
    (0..v.len()).map(|i| v.get(i).unwrap().clone()).collect()
}

#[test]
fn push_pop_lifo() {
    let mut v = DynArray::new();
    for i in 0..10 {
        v.push(i * i).unwrap();
    }
    assert_eq!(v.len(), 10);
    for i in (0..10).rev() {
        assert_eq!(v.pop(), Some(i * i));
    }
    assert_eq!(v.pop(), None);
}

#[test]
fn growth_is_geometric() {
    let mut v = DynArray::new();
    v.push(1).unwrap();
    assert_eq!(v.capacity(), 4);
    for i in 0..100_000 {
        v.push(i).unwrap();
    }
    assert_eq!(v.len(), 100_001);
    // 4, 8, 16, ... 131072: 16 allocations. Growing by +1 would need 100001.
    assert!(v.reallocs() <= 20, "{} reallocations", v.reallocs());
    assert!(v.capacity() >= v.len() && v.capacity() < 2 * v.len() + 4);
}

#[test]
fn get_bounds() {
    let mut v = DynArray::new();
    assert_eq!(v.get(0), None);
    v.push(7).unwrap();
    assert_eq!(v.get(0), Some(&7));
    assert_eq!(v.get(1), None);
}

#[test]
fn insert_and_remove_shift() {
    let mut v = DynArray::new();
    v.insert(0, 3).unwrap(); // [3]
    v.insert(0, 1).unwrap(); // [1 3]
    v.insert(1, 2).unwrap(); // [1 2 3]
    v.insert(3, 4).unwrap(); // [1 2 3 4]: i == len() appends
    assert_eq!(v.insert(9, 0), Err(VecError::OutOfRange));
    assert_eq!(contents(&v), [1, 2, 3, 4]);

    assert_eq!(v.remove(0), Ok(1)); // [2 3 4]
    assert_eq!(v.remove(2), Ok(4)); // [2 3]
    assert_eq!(v.remove(2), Err(VecError::OutOfRange));
    assert_eq!(contents(&v), [2, 3]);
}

#[test]
fn many_inserts_at_front() {
    let mut v = DynArray::new();
    for i in 0..1000 {
        v.insert(0, i).unwrap();
    }
    assert_eq!(contents(&v), (0..1000).rev().collect::<Vec<_>>());
}

#[test]
fn reserve_rejects_overflow() {
    let mut v = DynArray::new();
    v.push(42u32).unwrap();
    // Must be refused before anything is allocated, and v must be unchanged.
    assert_eq!(v.reserve(usize::MAX / 2), Err(VecError::CapacityOverflow));
    assert_eq!(v.reserve(DynArray::<u32>::max_capacity() + 1), Err(VecError::CapacityOverflow));
    assert_eq!(contents(&v), [42]);
    v.reserve(2).unwrap(); // smaller than the capacity: nothing to do
    assert_eq!(v.capacity(), 4);
    assert_eq!(v.reallocs(), 1);
}

#[test]
fn elements_are_moved_never_copied_or_lost() {
    // Rc counts its owners: a copy (clone) or a lost element would change the count.
    let token = Rc::new(());
    let mut v = DynArray::new();
    for _ in 0..50 {
        v.push(Rc::clone(&token)).unwrap();
    }
    v.insert(10, Rc::clone(&token)).unwrap();
    assert_eq!(Rc::strong_count(&token), 52);
    drop(v.remove(3).unwrap());
    drop(v.pop());
    assert_eq!(Rc::strong_count(&token), 50);
    let w = v; // moving the array moves the buffer, nothing else
    assert_eq!(w.len(), 49);
    drop(w); // dropping the array drops every element
    assert_eq!(Rc::strong_count(&token), 1);
}

#[test]
fn works_with_strings() {
    let mut v = DynArray::new();
    for w in ["gpio", "uart", "spi"] {
        v.push(w.to_string()).unwrap();
    }
    v.insert(1, "i2c".to_string()).unwrap();
    assert_eq!(contents(&v), ["gpio", "i2c", "uart", "spi"]);
    assert_eq!(v.remove(0).unwrap(), "gpio");
}
