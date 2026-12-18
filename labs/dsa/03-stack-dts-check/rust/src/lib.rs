//! Lab 2.1: a fixed-size stack, and a bracket checker for device tree sources built on it.
//! You edit src/fixed_stack.rs and the bracket handling in src/dts_check.rs.

use std::fmt;

/// Deepest nesting the checker accepts.
pub const DTS_MAX_DEPTH: usize = 64;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum DtsErrorKind {
    /// A closer with nothing open, e.g. "};" at top level.
    UnexpectedClose,
    /// The closer does not match the innermost opener: "{ ... >".
    Mismatch,
    /// End of input with an opener still open.
    Unclosed,
    /// More than DTS_MAX_DEPTH openers nested.
    TooDeep,
    /// End of input inside a "string" or a block comment.
    Unterminated,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct DtsError {
    pub kind: DtsErrorKind,
    pub line: u32, // 1-based position of the offending character
    pub col: u32,
    pub found: char,            // the character at line:col
    pub expected: Option<char>, // for Mismatch / Unclosed: the closer that was needed
}

impl fmt::Display for DtsErrorKind {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.write_str(match self {
            DtsErrorKind::UnexpectedClose => "unexpected closing bracket",
            DtsErrorKind::Mismatch => "mismatched bracket",
            DtsErrorKind::Unclosed => "unclosed bracket",
            DtsErrorKind::TooDeep => "nesting too deep",
            DtsErrorKind::Unterminated => "unterminated string or comment",
        })
    }
}

#[cfg(not(feature = "sol"))]
#[allow(unused_variables, unused_imports, unused_mut, dead_code)]
mod fixed_stack;
#[cfg(feature = "sol")]
#[path = "../solution/fixed_stack.rs"]
mod fixed_stack;

#[cfg(not(feature = "sol"))]
#[allow(unused_variables, unused_imports, dead_code, unused_mut, unreachable_code)]
mod dts_check;
#[cfg(feature = "sol")]
#[path = "../solution/dts_check.rs"]
mod dts_check;

pub use dts_check::dts_check;
pub use fixed_stack::FixedStack;
