"""Lab 7.2: edit distance for "did you mean CONFIG_VFAT_FS?" and an LCS line diff."""
from edits import Edit, Op  # noqa: F401  (you will need them)

# TODO (Lab 7.2).
#
# edit_distance (on the strings as they are; one step = one character):
#   D[i][j] for the first i characters of a and the first j of b. D[0][j] = j,
#   D[i][0] = i, D[i][j] = min(D[i-1][j] + 1, D[i][j-1] + 1, D[i-1][j-1] + (a[i-1] != b[j-1])).
#   Keep only two rows, prev and cur (lists of len(b) + 1); swap them after each i
#   (prev, cur = cur, prev swaps two references, it copies nothing).
#
# line_diff: L[i][j] = LCS length of the SUFFIXES a[i:] and b[j:], a table of
#   (na + 1) x (nb + 1). L = 0 when i == na or j == nb; equal lines: L[i+1][j+1] + 1;
#   else max(L[i+1][j], L[i][j+1]). Fill i and j from the end.
#   Then walk i = j = 0 forwards:
#     a[i] == b[j]                                    -> SAME, i += 1, j += 1
#     j == nb, or (i < na and L[i+1][j] >= L[i][j+1]) -> DELETE, i += 1
#     otherwise                                       -> INSERT, j += 1


def edit_distance(a, b):
    """Minimum number of single-character insertions, deletions and substitutions."""
    raise NotImplementedError("edit_distance")


def line_diff(a, b):
    """A list of Edit from the LCS table. On a tie, a deletion comes before an insertion."""
    raise NotImplementedError("line_diff")
