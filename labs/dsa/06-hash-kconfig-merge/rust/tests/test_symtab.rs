use dsa_hash_kconfig_merge::kconfig::{merge_file, parse_line, write_config};
use dsa_hash_kconfig_merge::{
    fnv1a, hlist_add_head, hlist_iter, hlist_remove, HList, SetResult, SymTab, SYMTAB_SIZE,
};

#[test]
fn fnv1a_vectors() {
    // Published FNV-1a 32-bit test vectors.
    assert_eq!(fnv1a(""), 0x811c_9dc5);
    assert_eq!(fnv1a("a"), 0xe40c_292c);
    assert_eq!(fnv1a("foobar"), 0xbf9c_f968);
    assert_eq!(fnv1a("\u{ff}"), 0x109d_d2b7); // two UTF-8 bytes c3 bf: hash bytes, not chars
}

fn items(h: &HList<i32>) -> Vec<i32> {
    hlist_iter(h).copied().collect()
}

#[test]
fn hlist_add_and_remove() {
    let mut h: HList<i32> = None;
    for v in [1, 2, 3] {
        hlist_add_head(&mut h, v);
    }
    assert_eq!(items(&h), [3, 2, 1]);
    assert_eq!(hlist_remove(&mut h, |&v| v == 2), Some(2)); // middle
    assert_eq!(items(&h), [3, 1]);
    assert_eq!(hlist_remove(&mut h, |&v| v == 3), Some(3)); // first: no special case
    assert_eq!(items(&h), [1]);
    assert_eq!(hlist_remove(&mut h, |&v| v == 9), None);
    assert_eq!(hlist_remove(&mut h, |&v| v == 1), Some(1)); // last one left
    assert!(h.is_none());
}

#[test]
fn set_find_replace() {
    let mut t = SymTab::new();
    let mut name = String::from("CONFIG_VFAT_FS");
    assert!(t.find("CONFIG_VFAT_FS").is_none());
    assert_eq!(t.set(&name, "m"), SetResult::Added);
    name.replace_range(7..8, "X"); // the table holds its own copy
    assert_eq!(t.find("CONFIG_VFAT_FS").map(|s| s.value.as_str()), Some("m"));
    assert_eq!(t.set("CONFIG_VFAT_FS", "m"), SetResult::Unchanged);
    assert_eq!(t.set("CONFIG_VFAT_FS", "y"), SetResult::Replaced);
    assert_eq!(t.find("CONFIG_VFAT_FS").map(|s| s.value.as_str()), Some("y"));
    assert_eq!(t.len(), 1);
    assert!(t.find("CONFIG_VFAT").is_none()); // a prefix is a different key
}

#[test]
fn colliding_names_share_a_bucket() {
    // Find two names in the same bucket (birthday paradox: quick).
    let names: Vec<String> = (0..2000).map(|i| format!("CONFIG_A{i}")).collect();
    let bucket = |s: &str| fnv1a(s) as usize & (SYMTAB_SIZE - 1);
    let (a, b) = names
        .iter()
        .enumerate()
        .find_map(|(i, a)| names[i + 1..].iter().find(|b| bucket(b) == bucket(a)).map(|b| (a, b)))
        .expect("two names in one bucket");
    let mut t = SymTab::new();
    assert_eq!(t.set(a, "1"), SetResult::Added);
    assert_eq!(t.set(b, "2"), SetResult::Added);
    assert_eq!(t.find(a).unwrap().value, "1");
    assert_eq!(t.find(b).unwrap().value, "2");
    assert_eq!(t.bucket(bucket(a)).count(), 2);
}

#[test]
fn ten_thousand_symbols() {
    let mut t = SymTab::new();
    for i in 0..10_000 {
        assert_eq!(t.set(&format!("CONFIG_SYM_{i}"), &i.to_string()), SetResult::Added);
    }
    assert_eq!(t.len(), 10_000);
    for i in 0..10_000 {
        assert_eq!(t.find(&format!("CONFIG_SYM_{i}")).map(|s| s.value.clone()), Some(i.to_string()));
    }
    let st = t.stats();
    // About 19.5 per bucket on average; a working hash keeps the worst under 40.
    assert!(st.longest > 0 && st.longest < 40, "longest bucket {}", st.longest);
    assert_eq!(st.empty, 0);
    t.clear();
    assert!(t.is_empty() && t.find("CONFIG_SYM_1").is_none());
}

/// Rename a symbol in place, behind the table's back: it stays in the bucket of its OLD
/// name. A find() that hashes the name and walks that one bucket cannot see it any more;
/// a find() that walks every symbol (all()) still finds it.
#[test]
fn find_looks_in_one_bucket() {
    let mut t = SymTab::new();
    assert_eq!(t.set("CONFIG_SPY_0", "y"), SetResult::Added);
    let home = SymTab::bucket_index("CONFIG_SPY_0");
    let moved = (1..).map(|i| format!("CONFIG_SPY_{i}")).find(|n| SymTab::bucket_index(n) != home).unwrap();
    t.rename_in_place("CONFIG_SPY_0", &moved);
    assert_eq!(t.all()[0].name, moved);
    assert!(t.find(&moved).is_none(), "found {moved}: find() did not use the hash");
}

#[test]
fn first_seen_order_is_kept() {
    let mut t = SymTab::new();
    for (n, v) in [("CONFIG_C", "y"), ("CONFIG_A", "y"), ("CONFIG_B", "y"), ("CONFIG_C", "m")] {
        t.set(n, v); // the replace of C must not move it to the end
    }
    let names: Vec<&str> = t.all().iter().map(|s| s.name.as_str()).collect();
    assert_eq!(names, ["CONFIG_C", "CONFIG_A", "CONFIG_B"]);
    assert_eq!(write_config(&t), "CONFIG_C=m\nCONFIG_A=y\nCONFIG_B=y\n");
}

#[test]
fn parse_config_lines() {
    assert_eq!(parse_line("CONFIG_VFAT_FS=m\n"), Some(("CONFIG_VFAT_FS", "m")));
    assert_eq!(parse_line("# CONFIG_DEBUG_INFO is not set\n"), Some(("CONFIG_DEBUG_INFO", "n")));
    assert_eq!(parse_line("# Kernel hacking\n"), None);
    assert_eq!(parse_line("\n"), None);
    assert_eq!(parse_line("CONFIG_CMDLINE=\"a=b c\"\n"), Some(("CONFIG_CMDLINE", "\"a=b c\"")));
}

#[test]
fn merge_sample_fragments() {
    let mut t = SymTab::new();
    let mut log = String::new();
    assert_eq!(merge_file(&mut t, "../samples/base.config", Some(&mut log)).unwrap(), 10);
    assert_eq!(merge_file(&mut t, "../samples/frag.cfg", Some(&mut log)).unwrap(), 5);
    assert_eq!(t.len(), 11);
    let value = |n: &str| t.find(n).map(|s| s.value.as_str());
    assert_eq!(value("CONFIG_VFAT_FS"), Some("y"));
    assert_eq!(value("CONFIG_DEBUG_INFO"), Some("y"));
    assert_eq!(value("CONFIG_USB_SERIAL"), Some("n"));
    assert_eq!(t.all().last().unwrap().name, "CONFIG_DYNAMIC_DEBUG");
    // LOG_BUF_SHIFT is set to the same value: no message
    assert_eq!(log.matches("is redefined by fragment").count(), 3);
}
