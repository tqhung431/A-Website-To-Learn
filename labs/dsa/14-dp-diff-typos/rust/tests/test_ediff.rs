use dsa_dp_diff_typos::{edit_distance, line_diff, suggest, Edit, Op};
use labtest::Rng;

/// Reference: the full (n+1) x (m+1) table.
fn ed_ref(a: &str, b: &str) -> usize {
    let (a, b) = (a.as_bytes(), b.as_bytes());
    let mut d = vec![vec![0usize; b.len() + 1]; a.len() + 1];
    for i in 0..=a.len() {
        for j in 0..=b.len() {
            d[i][j] = if i == 0 || j == 0 {
                i + j
            } else {
                (d[i - 1][j - 1] + usize::from(a[i - 1] != b[j - 1])).min(d[i - 1][j] + 1).min(d[i][j - 1] + 1)
            };
        }
    }
    d[a.len()][b.len()]
}

fn rand_str(rng: &mut Rng, max: u64) -> String {
    (0..rng.below(max + 1)).map(|_| b"abcd"[rng.below(4) as usize] as char).collect() // small alphabet
}

#[test]
fn edit_distance_known_pairs() {
    assert_eq!(edit_distance("kitten", "sitting"), 3);
    assert_eq!(edit_distance("flaw", "lawn"), 2);
    assert_eq!(edit_distance("", "abc"), 3);
    assert_eq!(edit_distance("abc", ""), 3);
    assert_eq!(edit_distance("", ""), 0);
    assert_eq!(edit_distance("CONFIG_VFAT_FS", "CONFIG_VFAT_FS"), 0);
    assert_eq!(edit_distance("CONFIG_VFAT_FSS", "CONFIG_VFAT_FS"), 1);
    assert_eq!(edit_distance("CONFIG_SPI_BCM2385", "CONFIG_SPI_BCM2835"), 2); // a swap is two edits
}

#[test]
fn edit_distance_matches_full_table() {
    let mut rng = Rng::new(43);
    for _ in 0..3000 {
        let (a, b) = (rand_str(&mut rng, 32), rand_str(&mut rng, 32));
        let d = edit_distance(&a, &b);
        assert_eq!(d, ed_ref(&a, &b), "{a:?} {b:?}");
        assert_eq!(d, edit_distance(&b, &a)); // symmetric
    }
}

fn e(op: Op, ai: usize, bi: usize) -> Edit {
    Edit { op, ai, bi }
}

#[test]
fn diff_small_example() {
    let d = line_diff(&["A", "B", "C"], &["A", "C", "D"]);
    assert_eq!(d, [e(Op::Same, 0, 0), e(Op::Delete, 1, 1), e(Op::Same, 2, 1), e(Op::Insert, 3, 2)]);
}

#[test]
fn diff_deletes_before_inserts() {
    let (a, b) = (["x", "old", "y"], ["x", "new", "y"]);
    let ops: Vec<Op> = line_diff(&a, &b).iter().map(|e| e.op).collect();
    assert_eq!(ops, [Op::Same, Op::Delete, Op::Insert, Op::Same]);
    let none: [&str; 0] = [];
    assert!(line_diff(&none, &b).iter().all(|e| e.op == Op::Insert)); // empty old file
    assert_eq!(line_diff(&none, &b).len(), 3);
    assert!(line_diff(&a, &none).iter().all(|e| e.op == Op::Delete));
}

fn lcs_ref(a: &[&str], b: &[&str]) -> usize {
    match (a.first(), b.first()) {
        (None, _) | (_, None) => 0,
        (Some(x), Some(y)) if x == y => 1 + lcs_ref(&a[1..], &b[1..]),
        _ => lcs_ref(&a[1..], b).max(lcs_ref(a, &b[1..])),
    }
}

/// The edits must rebuild both files, and keep exactly an LCS worth of lines.
#[test]
fn diff_is_valid_and_minimal() {
    let mut rng = Rng::new(47);
    for round in 0..2000 {
        let words = ["a", "b", "c"];
        let a: Vec<&str> = (0..rng.below(10)).map(|_| words[rng.below(3) as usize]).collect();
        let b: Vec<&str> = (0..rng.below(10)).map(|_| words[rng.below(3) as usize]).collect();
        let (mut ia, mut ib, mut same) = (0, 0, 0);
        for x in line_diff(&a, &b) {
            if x.op != Op::Insert {
                assert_eq!(x.ai, ia, "round {round}");
                ia += 1;
            }
            if x.op != Op::Delete {
                assert_eq!(x.bi, ib, "round {round}");
                ib += 1;
            }
            if x.op == Op::Same {
                assert_eq!(a[x.ai], b[x.bi]);
                same += 1;
            }
        }
        assert_eq!((ia, ib, same), (a.len(), b.len(), lcs_ref(&a, &b)), "round {round}");
    }
}

#[test]
fn suggest_kconfig_names() {
    let dict = ["CONFIG_VFAT_FS", "CONFIG_USB_SERIAL", "CONFIG_SPI_BCM2835", "CONFIG_MSDOS_FS"];
    assert_eq!(suggest("CONFIG_VFAT_FSS", &dict, 2), Some(0));
    assert_eq!(suggest("CONFIG_USB_SERAL", &dict, 2), Some(1));
    assert_eq!(suggest("CONFIG_SPI_BCM2385", &dict, 2), Some(2));
    assert_eq!(suggest("CONFIG_MY_VENDOR_HACK", &dict, 2), None);
}

#[test]
fn sample_typos() {
    let known = std::fs::read_to_string("../samples/known.txt").unwrap();
    let dict: Vec<&str> = known.lines().filter(|l| l.starts_with("CONFIG_")).collect();
    assert_eq!(dict.len(), 1586);
    assert_eq!(suggest("CONFIG_VFAT_FSS", &dict, 2).map(|i| dict[i]), Some("CONFIG_VFAT_FS"));
}
