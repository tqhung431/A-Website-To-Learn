"""Lab 7.2: edit distance and an LCS line diff. Reference solution."""
from edits import Edit, Op


def edit_distance(a, b):
    prev = list(range(len(b) + 1))  # row 0: "" -> b[:j] takes j insertions
    cur = [0] * (len(b) + 1)
    for i in range(1, len(a) + 1):
        cur[0] = i  # i deletions
        for j in range(1, len(b) + 1):
            cur[j] = min(prev[j] + 1,  # delete a[i-1]
                         cur[j - 1] + 1,  # insert b[j-1]
                         prev[j - 1] + (a[i - 1] != b[j - 1]))  # keep or substitute
        prev, cur = cur, prev  # swaps the two lists, copies nothing
    return prev[len(b)]


def line_diff(a, b):
    na, nb = len(a), len(b)
    # L[i][j] = LCS length of a[i:] and b[j:], filled backwards so the diff is written forwards.
    L = [[0] * (nb + 1) for _ in range(na + 1)]
    for i in range(na - 1, -1, -1):
        for j in range(nb - 1, -1, -1):
            L[i][j] = L[i + 1][j + 1] + 1 if a[i] == b[j] else max(L[i + 1][j], L[i][j + 1])
    out, i, j = [], 0, 0
    while i < na or j < nb:
        if i < na and j < nb and a[i] == b[j]:
            out.append(Edit(Op.SAME, i, j))
            i, j = i + 1, j + 1
        elif j == nb or (i < na and L[i + 1][j] >= L[i][j + 1]):
            out.append(Edit(Op.DELETE, i, j))  # dropping a[i] loses nothing
            i += 1
        else:
            out.append(Edit(Op.INSERT, i, j))
            j += 1
    return out
