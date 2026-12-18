//! Lab 7.2: two dynamic-programming tables over strings: edit (Levenshtein) distance for
//! "did you mean CONFIG_VFAT_FS?" suggestions, and the longest common subsequence of lines
//! for a minimal line diff. You edit src/ediff.rs.

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Op {
    Same,   // ' ' the line is in both
    Delete, // '-' only in a
    Insert, // '+' only in b
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct Edit {
    pub op: Op,
    pub ai: usize, // index into a (for Same and Delete)
    pub bi: usize, // index into b (for Same and Insert)
}

#[cfg(not(feature = "sol"))]
#[allow(unused_variables, unused_imports, unused_mut, dead_code)]
mod ediff;
#[cfg(feature = "sol")]
#[path = "../solution/ediff.rs"]
mod ediff;

pub use ediff::{edit_distance, line_diff};

/// Given: index of the word in dict closest to `word` with distance <= maxdist
/// (the first one on ties), or None.
pub fn suggest<S: AsRef<str>>(word: &str, dict: &[S], maxdist: usize) -> Option<usize> {
    let mut best = None;
    let mut best_d = maxdist + 1;
    for (i, w) in dict.iter().enumerate() {
        let d = edit_distance(word, w.as_ref());
        if d < best_d {
            (best, best_d) = (Some(i), d);
        }
    }
    best
}
