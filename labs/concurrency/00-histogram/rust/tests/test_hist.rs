//! Tests for Lab 0.1 (Rust).

use conc_histogram::{hist_parallel, hist_serial, hist_slice, BadThreads, MAX_THREADS};
use labtest::{deadline, Rng};

#[test]
fn slices_cover_every_byte_once() {
    for n in [0, 1, 7, 64, 1000] {
        for k in [1, 2, 3, 8, 64] {
            let mut next = 0;
            for i in 0..k {
                let r = hist_slice(n, k, i);
                assert_eq!(r.start, next);
                assert!(r.len() <= n / k + 1);
                next = r.end;
            }
            assert_eq!(next, n);
        }
    }
}

#[test]
fn rejects_bad_thread_counts() {
    assert_eq!(hist_parallel(&[1, 2, 3], 0), Err(BadThreads));
    assert_eq!(hist_parallel(&[1, 2, 3], MAX_THREADS + 1), Err(BadThreads));
}

#[test]
fn small_inputs() {
    let text = b"hello, world";
    let want = hist_serial(text);
    assert_eq!(want[b'l' as usize], 3);
    for t in 1..=16 {
        assert_eq!(hist_parallel(text, t).unwrap(), want, "{t} threads");
    }
    assert_eq!(hist_parallel(&[], 4).unwrap(), [0; 256]);
}

#[test]
fn one_hot_bin_many_threads() {
    deadline(60, || {
        let d = vec![b'A'; 4 << 20];
        assert_eq!(hist_parallel(&d, 8).unwrap()[b'A' as usize], d.len() as u64);
    });
}

#[test]
fn random_data_matches_serial() {
    deadline(60, || {
        let mut rng = Rng::new(42);
        let d: Vec<u8> = (0..(1 << 20) + 3).map(|_| rng.next_u64() as u8).collect();
        let want = hist_serial(&d);
        for t in [1, 2, 3, 4, 7, 16, 64] {
            assert_eq!(hist_parallel(&d, t).unwrap(), want, "{t} threads");
        }
    });
}
