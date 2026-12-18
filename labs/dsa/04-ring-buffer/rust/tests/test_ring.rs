use std::sync::atomic::{AtomicBool, Ordering};
use std::thread;

use dsa_ring_buffer::{BadSize, Ring};

#[test]
fn new_rejects_bad_sizes() {
    assert!(matches!(Ring::new(0), Err(BadSize)));
    assert!(matches!(Ring::new(6), Err(BadSize)));
    assert_eq!(Ring::new(8).unwrap().mask(), 7);
}

#[test]
fn fifo_full_and_empty() {
    let mut r = Ring::new(4).unwrap();
    let (mut p, mut c) = r.split();
    assert_eq!(c.get(), None);
    assert_eq!((c.count(), p.space()), (0, 4));
    for i in 1..=4 {
        assert!(p.put(i));
    }
    assert!(!p.put(5)); // all 4 slots usable, then full
    assert_eq!((c.count(), p.space()), (4, 0));
    for i in 1..=4 {
        assert_eq!(c.get(), Some(i));
    }
    assert_eq!(c.get(), None);
}

#[test]
fn counters_wrap_around_2_pow_32() {
    let mut r = Ring::new(8).unwrap();
    r.reset_to(u32::MAX - 2); // head will pass u32::MAX -> 0
    let (mut p, mut c) = r.split();
    for i in 0..8 {
        assert!(p.put(100 + i));
    }
    assert!(!p.put(0));
    assert_eq!(c.count(), 8);
    for i in 0..8 {
        assert_eq!(c.get(), Some(100 + i));
    }
    assert_eq!(c.count(), 0);
}

#[test]
fn bulk_write_read_wraps_inside_buffer() {
    let mut r = Ring::new(8).unwrap();
    let (mut p, mut c) = r.split();
    let msg = b"ABCDEFGHIJ\0";
    let mut out = [0u8; 16];

    assert_eq!(p.write(&msg[..5]), 5); // ABCDE
    assert_eq!(c.read(&mut out[..3]), 3); // take ABC, offset now 3
    assert_eq!(&out[..3], b"ABC");
    assert_eq!(p.write(&msg[5..]), 6); // only 6 fit: FGHIJ\0 wraps to the front
    assert_eq!(c.count(), 8);
    out = [0; 16];
    assert_eq!(c.read(&mut out), 8);
    assert_eq!(&out[..8], b"DEFGHIJ\0");
    assert_eq!(c.read(&mut out[..1]), 0);
}

// ---- Two threads: a producer (think: UART ISR) and a consumer ----

const TOTAL: u32 = 1 << 20;

fn pattern(i: u32) -> u8 {
    (i.wrapping_mul(31).wrapping_add(i >> 8)) as u8
}

#[test]
fn spsc_two_threads_lose_nothing() {
    let mut r = Ring::new(256).unwrap();
    {
        // Do not start threads on top of a ring that fails the single-thread basics.
        let (mut p, mut c) = r.split();
        let mut b = [0u8; 3];
        assert!(p.put(7) && c.get() == Some(7) && p.write(&b) == 3 && c.read(&mut b) == 3);
    }
    let (mut p, mut c) = r.split();
    let stop = AtomicBool::new(false); // set if the consumer gives up, so the producer exits
    let (mut got, mut bad, mut spins) = (0u32, 0u32, 0u64);

    thread::scope(|s| {
        s.spawn(|| {
            let mut i = 0;
            while i < TOTAL && !stop.load(Ordering::Relaxed) {
                let n = (TOTAL - i).min(37);
                let chunk: Vec<u8> = (i..i + n).map(pattern).collect();
                if i % 3 == 0 {
                    // mix single-byte and bulk writes
                    if p.put(chunk[0]) {
                        i += 1;
                    }
                } else {
                    i += p.write(&chunk) as u32;
                }
            }
        });
        let mut buf = [0u8; 64];
        while got < TOTAL && spins < 50_000_000 {
            let want = if got & 1 == 1 { 1 } else { buf.len() };
            let n = c.read(&mut buf[..want]);
            bad += (0..n).filter(|&k| buf[k] != pattern(got + k as u32)).count() as u32;
            got += n as u32;
            spins += 1;
        }
        stop.store(true, Ordering::Relaxed); // no-op if the producer already finished
    });
    assert_eq!(got, TOTAL);
    assert_eq!(bad, 0);
}
