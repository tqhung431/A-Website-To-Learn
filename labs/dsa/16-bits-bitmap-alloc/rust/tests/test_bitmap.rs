use dsa_bits_bitmap_alloc::*;
use labtest::Rng;

/// Random map with the given density (out of 16); the padding past size is random too.
/// The Vec is exactly words_for(size) long, so reading one word past the end panics.
fn map_random(rng: &mut Rng, size: usize, density: u64) -> (Vec<Word>, Vec<bool>) {
    let mut m: Vec<Word> = (0..words_for(size)).map(|_| rng.next_u64()).collect();
    let mut model = vec![false; size];
    for (i, bit) in model.iter_mut().enumerate() {
        *bit = rng.below(16) < density;
        let b: Word = 1 << (i % BITS_PER_WORD);
        if *bit {
            m[i / BITS_PER_WORD] |= b;
        } else {
            m[i / BITS_PER_WORD] &= !b;
        }
    }
    (m, model)
}

const SIZES: [usize; 9] = [1, 63, 64, 65, 127, 128, 130, 200, 1000];

#[test]
fn set_and_clear_ranges() {
    let size = 300;
    let mut m = vec![0 as Word; words_for(size)];
    let mut model = vec![false; size];

    bitmap_set(&mut m, 60, 10); // crosses the first word boundary
    assert_eq!(m[0], 0xf000_0000_0000_0000);
    assert_eq!(m[1], 0x3f);
    bitmap_clear(&mut m, 62, 3);
    assert_eq!(m[0], 0x3000_0000_0000_0000);
    assert_eq!(m[1], 0x3e);
    bitmap_set(&mut m, 0, 0);
    bitmap_clear(&mut m, 0, 0);
    m.fill(0);

    let mut rng = Rng::new(1);
    for round in 0..5000 {
        let start = rng.below(size as u64) as usize;
        let len = rng.below((size - start + 1) as u64) as usize;
        let set = rng.below(2) == 1;
        if set {
            bitmap_set(&mut m, start, len);
        } else {
            bitmap_clear(&mut m, start, len);
        }
        model[start..start + len].fill(set);
        for (i, &want) in model.iter().enumerate() {
            assert_eq!(test_bit(i, &m), want, "round {round}: bit {i} after set={set} {start}+{len}");
        }
    }
    bitmap_set(&mut m, 0, size); // whole map, last word partial
    assert_eq!(find_next_zero_bit(&m, size, 0), size);
    let mut exact = vec![0 as Word; 2];
    bitmap_set(&mut exact, 0, 128); // ends on a word boundary
    assert_eq!(exact, [!0, !0]);
}

#[test]
fn find_next_matches_model() {
    let mut rng = Rng::new(88_172_645_463_325_252);
    for size in SIZES {
        for density in (0..=16).step_by(2) {
            let (m, model) = map_random(&mut rng, size, density);
            for start in 0..=size + 1 {
                let from = start.min(size);
                let one = (from..size).find(|&i| model[i]).unwrap_or(size);
                let zero = (from..size).find(|&i| !model[i]).unwrap_or(size);
                assert_eq!(find_next_bit(&m, size, start), one, "size {size} density {density} start {start}");
                assert_eq!(find_next_zero_bit(&m, size, start), zero, "size {size} density {density} start {start}");
            }
        }
    }
}

fn area_model(model: &[bool], size: usize, start: usize, nr: usize, align_mask: usize) -> usize {
    let mut c = (start + align_mask) & !align_mask;
    while c < size && nr <= size - c {
        if model[c..c + nr].iter().all(|&b| !b) {
            return c;
        }
        c += align_mask + 1;
    }
    size
}

#[test]
fn zero_area_matches_model() {
    const MASKS: [usize; 7] = [0, 1, 3, 7, 15, 63, 127];
    let mut rng = Rng::new(7);
    for _ in 0..20000 {
        let size = SIZES[rng.below(9) as usize];
        let nr = 1 + rng.below(24) as usize;
        let mask = MASKS[rng.below(7) as usize];
        let start = rng.below(size as u64 + 1) as usize;
        let density = rng.below(12);
        let (m, model) = map_random(&mut rng, size, density);
        assert_eq!(
            find_next_zero_area(&m, size, start, nr, mask),
            area_model(&model, size, start, nr, mask),
            "size {size} start {start} nr {nr} align_mask {mask}"
        );
    }
}

#[test]
fn pool_matches_model() {
    const N: usize = 1000;
    const LIVE: usize = 64;
    let mut p = BitmapPool::new(N);
    let mut live: Vec<(usize, usize)> = Vec::new();
    let mut model = vec![false; N];
    let (mut allocs, mut nomem) = (0, 0);
    let mut rng = Rng::new(31);

    for round in 0..20000 {
        if live.len() < LIVE && (rng.below(3) != 0 || live.is_empty()) {
            let span = if rng.below(4) != 0 { 16 } else { 128 };
            let nr = 1 + rng.below(span) as usize;
            let order = rng.below(6) as u32;
            let want = area_model(&model, N, 0, nr, (1 << order) - 1);
            let got = p.alloc(nr, order);
            if want == N {
                nomem += 1;
                assert_eq!(got, None, "round {round}: alloc({nr}, {order}) should fail");
                continue;
            }
            assert_eq!(got, Some(want), "round {round}: alloc({nr}, {order})");
            allocs += 1;
            model[want..want + nr].fill(true);
            live.push((want, nr));
        } else {
            let k = rng.below(live.len() as u64) as usize;
            let (start, nr) = live.swap_remove(k);
            assert!(p.free(start, nr), "round {round}: free of a live allocation failed");
            model[start..start + nr].fill(false);
            assert!(!p.free(start, nr), "round {round}: double free was not refused");
        }
        for (i, &want) in model.iter().enumerate() {
            assert_eq!(test_bit(i, p.map()), want, "round {round}: bit {i} differs");
        }
    }
    assert!(allocs > 5000, "{allocs}");
    assert!(nomem > 100, "{nomem}");
}

#[test]
fn pool_edges() {
    let mut p = BitmapPool::new(100);
    assert_eq!(p.alloc(101, 0), None);
    assert_eq!(p.alloc(1, 7), Some(0)); // align 128: only index 0 fits
    assert_eq!(p.alloc(1, 7), None);
    assert_eq!(p.alloc(3, 2), Some(4));
    assert_eq!(p.alloc(92, 0), Some(7)); // fills 7..98
    assert_eq!(p.alloc(4, 0), None); // free: 1-3 and 99, no run of 4
    assert_eq!(p.alloc(1, 0), Some(1));
    assert!(p.free(4, 3));
    assert!(!p.free(4, 3)); // double free
    assert!(!p.free(2, 1)); // never allocated
    assert!(!p.free(98, 2)); // 99 is free: nothing must change
    assert!(test_bit(98, p.map()));
    assert!(!p.free(99, 2)); // runs past the pool
    assert!(!p.free(0, 0));
    assert!(!p.free(7, usize::MAX)); // start + nr overflows
    assert_eq!(p.alloc(5, 0), Some(2)); // 2..6
}

#[test]
#[should_panic(expected = "nr == 0")]
fn alloc_zero_is_a_bug() {
    BitmapPool::new(100).alloc(0, 0);
}

#[test]
#[should_panic(expected = "alignment")]
fn alloc_huge_alignment_is_a_bug() {
    BitmapPool::new(100).alloc(1, BITS_PER_WORD as u32);
}
