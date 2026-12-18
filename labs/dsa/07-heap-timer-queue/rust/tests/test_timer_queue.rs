use dsa_heap_timer_queue::{tick_before, AddError, TimerId, TimerQueue};
use labtest::Rng;

const CAP: usize = 64;
const T: fn(usize) -> TimerId = TimerId;

#[test]
fn pops_in_deadline_order() {
    let mut q = TimerQueue::new(CAP, CAP);
    for (i, e) in [50, 10, 30, 20, 40].into_iter().enumerate() {
        assert_eq!(q.add(T(i), e), Ok(()));
    }
    assert!(q.check());
    assert_eq!(q.peek(), Some(T(1)));
    assert_eq!(q.pop_expired(5), None); // nothing due yet
    assert_eq!(q.len(), 5);
    for want in [10, 20, 30, 40, 50] {
        let id = q.pop_expired(100).expect("a due timer");
        assert_eq!(q.timer(id).expires, want);
        assert_eq!(q.timer(id).idx, None);
        assert!(q.check());
    }
    assert_eq!(q.pop_expired(100), None);
}

#[test]
fn due_exactly_at_expires() {
    let mut q = TimerQueue::new(1, 1);
    q.add(T(0), 1000).unwrap();
    assert_eq!(q.pop_expired(999), None);
    assert_eq!(q.pop_expired(1000), Some(T(0)));
}

#[test]
fn equal_deadlines_fire_in_add_order() {
    let mut q = TimerQueue::new(8, 8);
    for i in 0..8 {
        q.add(T(i), 7).unwrap();
    }
    let order: Vec<usize> = std::iter::from_fn(|| q.pop_expired(7)).take(9).map(|t| t.0).collect();
    assert_eq!(order, [0, 1, 2, 3, 4, 5, 6, 7]);
}

#[test]
fn tick_counter_wraps_around() {
    let mut q = TimerQueue::new(4, 4);
    // now = u32::MAX - 10: deadlines 3 and 10 are AFTER the wrap, i.e. later.
    for (i, e) in [10, u32::MAX, 3, u32::MAX - 5].into_iter().enumerate() {
        q.add(T(i), e).unwrap();
    }
    assert_eq!(q.peek(), Some(T(3))); // a plain `<` would pick 3
    assert_eq!(q.pop_expired(u32::MAX - 1), Some(T(3)));
    assert_eq!(q.pop_expired(u32::MAX - 1), None);
    assert_eq!(q.pop_expired(20), Some(T(1)));
    assert_eq!(q.pop_expired(20), Some(T(2)));
    assert_eq!(q.pop_expired(20), Some(T(0)));
}

#[test]
fn error_cases() {
    let mut q = TimerQueue::new(4, 3);
    assert!(!q.cancel(T(0))); // never queued
    assert_eq!(q.add(T(0), 5), Ok(()));
    assert_eq!(q.add(T(0), 6), Err(AddError::AlreadyQueued));
    assert_eq!(q.add(T(1), 5), Ok(()));
    assert_eq!(q.add(T(2), 5), Ok(()));
    assert_eq!(q.add(T(3), 5), Err(AddError::Full));
    assert_eq!(q.timer(T(3)).idx, None);
    assert!(q.cancel(T(1)));
    assert!(!q.cancel(T(1)));
    assert_eq!(q.add(T(3), 5), Ok(())); // room again
    assert_eq!(q.len(), 3);
    assert!(q.check());
}

/// Heap after adding 1,10,2,11,12,3,4: [1, 10, 2, 11, 12, 3, 4]. Cancelling 12 (index 4)
/// moves the last timer (4) into index 4, under parent 10: it must sift UP, not down.
#[test]
fn cancel_may_need_sift_up() {
    let mut q = TimerQueue::new(7, 7);
    for (i, e) in [1, 10, 2, 11, 12, 3, 4].into_iter().enumerate() {
        q.add(T(i), e).unwrap();
    }
    assert_eq!(q.timer(T(4)).idx, Some(4));
    assert!(q.cancel(T(4)));
    assert!(q.check());
    assert_eq!(q.timer(T(6)).idx, Some(1));
    for want in [1, 2, 3, 4, 10, 11] {
        let id = q.pop_expired(100).unwrap();
        assert_eq!(q.timer(id).expires, want);
    }
}

/// Random add / cancel / pop, compared with a brute-force model.
#[test]
fn matches_reference_model() {
    let mut q = TimerQueue::new(CAP, CAP);
    let mut now = u32::MAX - 30_000; // the tick counter wraps mid-test
    let mut model: [Option<(u32, u32)>; CAP] = [None; CAP]; // (expires, seq) if queued
    let mut seq = 0u32;
    let mut rng = Rng::new(11);

    for op in 0..200_000 {
        let i = rng.below(CAP as u64) as usize;
        match rng.below(4) {
            0 | 1 => {
                let e = now.wrapping_add(rng.below(2000) as u32);
                let got = q.add(T(i), e);
                if model[i].is_some() {
                    assert_eq!(got, Err(AddError::AlreadyQueued), "op {op}");
                } else {
                    assert_eq!(got, Ok(()), "op {op}");
                    model[i] = Some((e, seq));
                    seq += 1;
                }
            }
            2 => {
                assert_eq!(q.cancel(T(i)), model[i].is_some(), "op {op}");
                model[i] = None;
            }
            _ => {
                now = now.wrapping_add(rng.below(40) as u32);
                let best = (0..CAP)
                    .filter_map(|k| model[k].map(|m| (k, m)))
                    .filter(|&(_, (e, _))| !tick_before(now, e))
                    .min_by(|&(_, (ea, sa)), &(_, (eb, sb))| {
                        if ea == eb { sa.cmp(&sb) } else if tick_before(ea, eb) { std::cmp::Ordering::Less } else { std::cmp::Ordering::Greater }
                    })
                    .map(|(k, _)| k);
                assert_eq!(q.pop_expired(now), best.map(T), "op {op}");
                if let Some(k) = best {
                    model[k] = None;
                }
            }
        }
        assert!(q.check(), "heap broken after op {op}");
    }
}

/// A tick handler drives 20 periodic timers for 100 000 ticks.
#[test]
fn periodic_timers_fire_on_time() {
    let mut q = TimerQueue::new(20, 20);
    let period: Vec<u32> = (0..20).map(|i| 3 + i * 7).collect();
    let mut fired = [0u32; 20];
    for (i, &p) in period.iter().enumerate() {
        q.add(T(i), p).unwrap();
    }
    for now in 1..=100_000 {
        while let Some(id) = q.pop_expired(now) {
            assert_eq!(q.timer(id).expires, now, "timer {} late", id.0);
            fired[id.0] += 1;
            let next = q.timer(id).expires + period[id.0]; // re-arm from the deadline: no drift
            q.add(id, next).unwrap();
        }
    }
    for i in 0..20 {
        assert_eq!(fired[i], 100_000 / period[i]);
    }
}
