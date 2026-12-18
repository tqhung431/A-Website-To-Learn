use crate::{Edit, Op};

// TODO (Lab 7.2).
//
// edit_distance (on bytes: a.as_bytes()): D[i][j] for the first i bytes of a and the first
//   j bytes of b. D[0][j] = j, D[i][0] = i,
//   D[i][j] = min(D[i-1][j] + 1, D[i][j-1] + 1, D[i-1][j-1] + (a[i-1] != b[j-1])).
//   Keep only two rows, prev and cur (Vecs of b.len() + 1); std::mem::swap them after each i.
//
// line_diff: L[i][j] = LCS length of the SUFFIXES a[i..] and b[j..], a table of
//   (na + 1) x (nb + 1). L = 0 when i == na or j == nb; equal lines: L[i+1][j+1] + 1;
//   else max(L[i+1][j], L[i][j+1]). Fill i and j from the end ((0..na).rev()).
//   Then walk i = j = 0 forwards:
//     a[i] == b[j]                                   -> Same, i += 1, j += 1
//     j == nb, or (i < na and L[i+1][j] >= L[i][j+1])  -> Delete, i += 1
//     otherwise                                      -> Insert, j += 1
//   Compare lines with a[i].as_ref() == b[j].as_ref().

/// Minimum number of single-byte insertions, deletions and substitutions turning a into b.
pub fn edit_distance(a: &str, b: &str) -> usize {
    todo!("edit_distance")
}

/// Line diff from the LCS table. On a tie, a deletion comes before an insertion.
pub fn line_diff<S: AsRef<str>>(a: &[S], b: &[S]) -> Vec<Edit> {
    todo!("line_diff")
}
