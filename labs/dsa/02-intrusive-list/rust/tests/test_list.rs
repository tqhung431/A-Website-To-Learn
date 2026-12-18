use dsa_intrusive_list::{Link, ListArena, NIL};

/// One task can sit on two lists at once: one arena per list, node i = task i.
struct Task {
    prio: i32,
    name: char,
}

/// Walk forward and check that every next.prev points back, and that we come home.
fn consistent(a: &ListArena, h: usize) -> bool {
    let mut p = h;
    for _ in 0..1000 {
        let next = a.link(p).next;
        if next == NIL || a.link(next).prev != p {
            return false;
        }
        p = next;
        if p == h {
            return true;
        }
    }
    false
}

fn names(a: &ListArena, h: usize, tasks: &[Task]) -> String {
    assert!(consistent(a, h), "list is broken");
    a.iter(h).map(|i| tasks[i].name).collect()
}

fn tasks(prios: &[i32]) -> Vec<Task> {
    prios.iter().enumerate().map(|(i, &prio)| Task { prio, name: (b'a' + i as u8) as char }).collect()
}

#[test]
fn empty_list() {
    let mut a = ListArena::new(0);
    let h = a.new_head(); // new_head calls your init()
    assert_eq!(a.link(h), Link { next: h, prev: h });
    assert!(a.is_empty(h));
    assert!(consistent(&a, h));
}

#[test]
fn add_tail_is_fifo_add_is_lifo() {
    let t = tasks(&[0, 0, 0]);
    let (mut run, mut all) = (ListArena::new(3), ListArena::new(3));
    let (q, s) = (run.new_head(), all.new_head());
    for i in 0..3 {
        run.add_tail(i, q);
        all.add(i, s);
    }
    assert!(!run.is_empty(q));
    assert_eq!(names(&run, q, &t), "abc");
    assert_eq!(names(&all, s, &t), "cba");
}

#[test]
fn del_unlinks_and_poisons() {
    let t = tasks(&[0, 0, 0]);
    let mut run = ListArena::new(3);
    let q = run.new_head();
    for i in 0..3 {
        run.add_tail(i, q);
    }
    run.del(1);
    assert_eq!(run.link(1), Link { next: NIL, prev: NIL });
    assert_eq!(names(&run, q, &t), "ac");
    run.del(0);
    run.del(2);
    assert!(run.is_empty(q));
    assert!(consistent(&run, q));
}

/// Insert keeping the run queue sorted by prio; equal prios keep arrival order.
fn enqueue_sorted(run: &mut ListArena, q: usize, t: &[Task], n: usize) {
    let first_greater = run.iter(q).find(|&pos| t[pos].prio > t[n].prio);
    match first_greater {
        Some(pos) => run.add_tail(n, pos), // "before pos"
        None => run.add_tail(n, q),
    }
}

#[test]
fn sorted_insert_and_removal() {
    let t = tasks(&[3, 1, 2, 1, 3, 0]);
    let (mut run, mut all) = (ListArena::new(6), ListArena::new(6));
    let (q, everyone) = (run.new_head(), all.new_head());
    for i in 0..6 {
        all.add_tail(i, everyone);
    }
    for i in all.iter(everyone) {
        enqueue_sorted(&mut run, q, &t, i);
    }
    assert_eq!(names(&run, q, &t), "fbdcae"); // prio 0: f; 1: b d; 2: c; 3: a e

    // Remove every prio-1 task. Collect first: iter() borrows the arena.
    let doomed: Vec<usize> = run.iter(q).filter(|&i| t[i].prio == 1).collect();
    for i in doomed {
        run.del(i);
    }
    assert_eq!(names(&run, q, &t), "fcae");
    assert_eq!(names(&all, everyone, &t), "abcdef"); // the other list is untouched
}

#[test]
fn move_between_lists() {
    // A task moves from the ready list to a wait list and back: del + add_tail, no allocation.
    let t = tasks(&[0, 0, 0, 0]);
    let mut a = ListArena::new(4);
    let (ready, wait) = (a.new_head(), a.new_head());
    for i in 0..4 {
        a.add_tail(i, ready);
    }
    a.del(2);
    a.add_tail(2, wait);
    a.del(0);
    a.add(0, wait);
    assert_eq!(names(&a, ready, &t), "bd");
    assert_eq!(names(&a, wait, &t), "ac");
    a.del(2);
    a.add_tail(2, ready);
    assert_eq!(names(&a, ready, &t), "bdc");
    assert_eq!(names(&a, wait, &t), "a");
}
