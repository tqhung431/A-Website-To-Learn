use crate::{DtsError, DtsErrorKind, FixedStack, DTS_MAX_DEPTH};

#[derive(Clone, Copy)]
struct Opener {
    ch: u8,
    line: u32,
    col: u32,
}

fn closer_for(open: u8) -> u8 {
    match open {
        b'(' => b')',
        b'[' => b']',
        b'{' => b'}',
        b'<' => b'>',
        _ => 0,
    }
}

#[derive(PartialEq)]
enum Mode {
    Code,
    Str,
    LineComment,
    BlockComment,
}

/// Ok(()) if every bracket in `src` is closed by the right one, outside strings and comments.
pub fn dts_check(src: &str) -> Result<(), DtsError> {
    let s = src.as_bytes();
    let at = |i: usize| s.get(i).copied().unwrap_or(0);
    let err = |kind, line, col, found: u8, expected: u8| DtsError {
        kind,
        line,
        col,
        found: found as char,
        expected: (expected != 0).then_some(expected as char),
    };
    let mut st: FixedStack<Opener, DTS_MAX_DEPTH> = FixedStack::new();
    let (mut line, mut col) = (1u32, 0u32);
    let (mut sline, mut scol) = (0u32, 0u32); // where the current string/comment started
    let mut mode = Mode::Code;
    let mut i = 0;

    while i < s.len() {
        let c = s[i];
        i += 1;
        if c == b'\n' {
            line += 1;
            col = 0;
            if mode == Mode::LineComment {
                mode = Mode::Code;
            }
            continue;
        }
        col += 1;

        match mode {
            Mode::Str => {
                if c == b'\\' && at(i) != 0 && at(i) != b'\n' {
                    i += 1; // skip the escaped character
                    col += 1;
                } else if c == b'"' {
                    mode = Mode::Code;
                }
                continue;
            }
            Mode::LineComment => continue,
            Mode::BlockComment => {
                if c == b'*' && at(i) == b'/' {
                    i += 1;
                    col += 1;
                    mode = Mode::Code;
                }
                continue;
            }
            Mode::Code => {}
        }

        match c {
            b'"' => (mode, sline, scol) = (Mode::Str, line, col),
            b'/' if at(i) == b'/' => mode = Mode::LineComment,
            b'/' if at(i) == b'*' => {
                (mode, sline, scol) = (Mode::BlockComment, line, col);
                i += 1;
                col += 1;
            }
            b'(' | b'[' | b'{' | b'<' => {
                // TODO (Lab 2.1): push an Opener; report DtsErrorKind::TooDeep if the stack is full.
                todo!("opening bracket")
            }
            b')' | b']' | b'}' | b'>' => {
                // TODO (Lab 2.1): pop; report UnexpectedClose (nothing open) or Mismatch
                // (expected: closer_for(the opener)).
                todo!("closing bracket")
            }
            _ => {}
        }
    }

    if mode == Mode::Str || mode == Mode::BlockComment {
        let found = if mode == Mode::Str { b'"' } else { b'/' };
        return Err(err(DtsErrorKind::Unterminated, sline, scol, found, 0));
    }
    // TODO (Lab 2.1): if an opener is left, report Unclosed at the INNERMOST one (peek).
    Ok(())
}
