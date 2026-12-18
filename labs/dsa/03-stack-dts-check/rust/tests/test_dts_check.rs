use dsa_stack_dts_check::{dts_check, DtsErrorKind as K, FixedStack, DTS_MAX_DEPTH};

fn kind(src: &str) -> Option<K> {
    dts_check(src).err().map(|e| e.kind)
}

#[test]
fn fixed_stack_basics() {
    let mut s: FixedStack<i32, 2> = FixedStack::new();
    assert_eq!(s.pop(), None);
    assert_eq!(s.peek(), None);
    assert_eq!(s.push(1), Ok(()));
    assert_eq!(s.push(2), Ok(()));
    assert_eq!(s.push(3), Err(3)); // full: the item comes back
    assert_eq!((s.peek(), s.len()), (Some(&2), 2));
    assert_eq!(s.pop(), Some(2));
    assert_eq!(s.pop(), Some(1));
    assert_eq!(s.pop(), None);
}

#[test]
fn fixed_stack_holds_strings() {
    let mut s: FixedStack<String, 3> = FixedStack::new();
    s.push("a".into()).unwrap();
    s.push("b".into()).unwrap();
    assert_eq!(s.pop().as_deref(), Some("b"));
    assert_eq!(s.peek().map(String::as_str), Some("a"));
}

#[test]
fn balanced_sources() {
    assert_eq!(dts_check(""), Ok(()));
    assert_eq!(dts_check("/ { };"), Ok(()));
    assert_eq!(dts_check("/ { a { reg = <0x0 0x1000>; b = [00 11]; }; };"), Ok(()));
    assert_eq!(dts_check("x = <(1 + (2 * 3))>;"), Ok(()));
}

#[test]
fn ignores_strings_and_comments() {
    assert_eq!(dts_check("/ { s = \"}}}>>]\"; };"), Ok(()));
    assert_eq!(dts_check("/ { s = \"a \\\" } b\"; };"), Ok(())); // escaped quote
    assert_eq!(dts_check("/ { // } ] >\n};"), Ok(()));
    assert_eq!(dts_check("/ { /* } \n ] */ };"), Ok(()));
}

#[test]
fn unexpected_close() {
    let e = dts_check("/ { };\n};").unwrap_err();
    assert_eq!((e.kind, e.line, e.col, e.found), (K::UnexpectedClose, 2, 1, '}'));
}

#[test]
fn mismatch_reports_expected_closer() {
    // the '<' on line 2 is closed by '}' on line 3
    let e = dts_check("/ {\n\treg = <0x0 0x1000;\n};\n").unwrap_err();
    assert_eq!((e.kind, e.line, e.col, e.found, e.expected), (K::Mismatch, 3, 1, '}', Some('>')));
}

#[test]
fn unclosed_points_at_innermost_opener() {
    let e = dts_check("/ {\n\tnode {\n\t\tx = <1>;\n").unwrap_err();
    // "node {": the innermost, not the root "/ {"
    assert_eq!((e.kind, e.line, e.col, e.found, e.expected), (K::Unclosed, 2, 7, '{', Some('}')));
}

#[test]
fn depth_limit() {
    let src = "{".repeat(DTS_MAX_DEPTH) + &"}".repeat(DTS_MAX_DEPTH);
    assert_eq!(dts_check(&src), Ok(())); // exactly the limit is fine
    let e = dts_check(&"(".repeat(DTS_MAX_DEPTH + 1)).unwrap_err();
    assert_eq!((e.kind, e.col), (K::TooDeep, DTS_MAX_DEPTH as u32 + 1));
}

#[test]
fn unterminated() {
    let e = dts_check("/ {\n\ts = \"oops;\n};\n").unwrap_err();
    assert_eq!((e.kind, e.line, e.col), (K::Unterminated, 2, 6));
    assert_eq!(kind("/ { /* never closed"), Some(K::Unterminated));
}

#[test]
fn sample_files() {
    let good = std::fs::read_to_string("../samples/good.dts").unwrap();
    assert_eq!(dts_check(&good), Ok(()));
    let bad = std::fs::read_to_string("../samples/bad.dts").unwrap();
    assert!(dts_check(&bad).is_err());
}
