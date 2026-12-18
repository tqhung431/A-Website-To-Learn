use crate::{Edit, Op};

/// Minimum number of single-byte insertions, deletions and substitutions turning a into b.
/// Keeps only two rows of the table: O(|b|) memory.
pub fn edit_distance(a: &str, b: &str) -> usize {
    let (a, b) = (a.as_bytes(), b.as_bytes());
    // D[i][j] = distance between the first i bytes of a and the first j bytes of b.
    // Row 0: turning "" into b[..j] takes j insertions.
    let mut prev: Vec<usize> = (0..=b.len()).collect();
    let mut cur = vec![0; b.len() + 1];

    for i in 1..=a.len() {
        cur[0] = i; // i deletions
        for j in 1..=b.len() {
            cur[j] = (prev[j] + 1) // delete a[i-1]
                .min(cur[j - 1] + 1) // insert b[j-1]
                .min(prev[j - 1] + usize::from(a[i - 1] != b[j - 1])); // keep or substitute
        }
        std::mem::swap(&mut prev, &mut cur); // swaps the buffers, no copy
    }
    prev[b.len()]
}

/// Line diff from the LCS table: at most a.len() + b.len() edits. On a tie, a deletion
/// comes before an insertion (like diff -u).
pub fn line_diff<S: AsRef<str>>(a: &[S], b: &[S]) -> Vec<Edit> {
    let (na, nb) = (a.len(), b.len());
    let eq = |i: usize, j: usize| a[i].as_ref() == b[j].as_ref();
    // L[i][j] = length of the LCS of a[i..] and b[j..] (suffixes), filled backwards so the
    // diff can then be written forwards. Row na and column nb stay 0.
    let mut l = vec![vec![0u32; nb + 1]; na + 1];
    for i in (0..na).rev() {
        for j in (0..nb).rev() {
            l[i][j] = if eq(i, j) { l[i + 1][j + 1] + 1 } else { l[i + 1][j].max(l[i][j + 1]) };
        }
    }

    let mut out = Vec::with_capacity(na + nb);
    let (mut i, mut j) = (0, 0);
    while i < na || j < nb {
        if i < na && j < nb && eq(i, j) {
            out.push(Edit { op: Op::Same, ai: i, bi: j });
            (i, j) = (i + 1, j + 1);
        } else if j == nb || (i < na && l[i + 1][j] >= l[i][j + 1]) {
            out.push(Edit { op: Op::Delete, ai: i, bi: j }); // dropping a[i] loses nothing
            i += 1;
        } else {
            out.push(Edit { op: Op::Insert, ai: i, bi: j });
            j += 1;
        }
    }
    out
}
