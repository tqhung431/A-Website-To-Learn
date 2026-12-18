use dsa_dp_flash_budget::{knapsack, parse_features, BitTable, Feature, KnapsackResult};
use labtest::Rng;

fn feat(kib: u32, value: u32) -> Feature {
    Feature { name: "f".into(), kib, value }
}

/// Is r.chosen a subset that fits and is worth exactly r.value?
fn consistent(f: &[Feature], budget: u32, r: &KnapsackResult) -> bool {
    let picked = f.iter().zip(&r.chosen).filter(|(_, &c)| c).map(|(x, _)| x);
    let (kib, v) = picked.fold((0u64, 0u64), |(k, v), x| (k + x.kib as u64, v + x.value as u64));
    r.chosen.len() == f.len() && kib <= budget as u64 && v == r.value as u64
}

#[test]
fn bit_table() {
    let mut t = BitTable::new(3, 130);
    t.set(1, 0);
    t.set(2, 129);
    assert!(t.get(1, 0) && t.get(2, 129) && !t.get(0, 0) && !t.get(1, 129));
    assert_eq!(t.bytes(), 3 * 3 * 8);
}

#[test]
fn textbook_example() {
    let f = [feat(10, 60), feat(20, 100), feat(30, 120)];
    let r = knapsack(&f, 50);
    assert_eq!(r.value, 220); // items 1 and 2, not the best ratio item 0
    assert_eq!(r.chosen, [false, true, true]);
    assert!(consistent(&f, 50, &r));
}

#[test]
fn each_feature_at_most_once() {
    let r = knapsack(&[feat(10, 10)], 100);
    assert_eq!(r.value, 10); // an upward loop would take it 10 times
    assert_eq!(r.chosen, [true]);
}

#[test]
fn edge_cases() {
    assert_eq!(knapsack(&[feat(200, 99)], 100), KnapsackResult { value: 0, chosen: vec![false] }); // does not fit
    assert_eq!(knapsack(&[], 100).value, 0); // no features
    let f = [feat(0, 7), feat(5, 3)]; // the first costs nothing: always worth taking
    assert_eq!(knapsack(&f, 0), KnapsackResult { value: 7, chosen: vec![true, false] });
    assert_eq!(knapsack(&f, 5), KnapsackResult { value: 10, chosen: vec![true, true] });
}

fn brute(f: &[Feature], budget: u32) -> u32 {
    (0u32..1 << f.len())
        .filter_map(|mask| {
            let (k, v) = (0..f.len())
                .filter(|i| mask >> i & 1 == 1)
                .fold((0u64, 0u64), |(k, v), i| (k + f[i].kib as u64, v + f[i].value as u64));
            (k <= budget as u64).then_some(v as u32)
        })
        .max()
        .unwrap()
}

#[test]
fn matches_brute_force() {
    let mut rng = Rng::new(41);
    for round in 0..300 {
        let f: Vec<Feature> = (0..1 + rng.below(15)).map(|_| feat(rng.below(120) as u32, rng.below(100) as u32)).collect();
        let budget = rng.below(300) as u32;
        let r = knapsack(&f, budget);
        assert_eq!(r.value, brute(&f, budget), "round {round}");
        assert!(consistent(&f, budget, &r), "round {round}");
    }
}

#[test]
fn sample_features() {
    let f = parse_features(&std::fs::read_to_string("../samples/features.txt").unwrap());
    assert_eq!(f.len(), 13);
    let r = knapsack(&f, 1024);
    assert_eq!(r.value, 565);
    assert!(consistent(&f, 1024, &r));
}
