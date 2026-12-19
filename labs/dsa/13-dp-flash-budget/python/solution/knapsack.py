"""Lab 7.1: 0/1 knapsack with one dp row and a bit table. Reference solution."""
from features import BitTable, KnapsackResult


def knapsack(f, budget):
    dp = [0] * (budget + 1)  # dp[c] = best value with capacity c so far
    keep = BitTable(len(f), budget + 1)  # bit (i, c): feature i improved dp[c]
    for i, x in enumerate(f):
        # Go DOWN so that dp[c - kib] still holds the value WITHOUT feature i.
        for c in range(budget, x.kib - 1, -1):
            with_i = dp[c - x.kib] + x.value
            if with_i > dp[c]:
                dp[c] = with_i
                keep.set(i, c)
    chosen = [False] * len(f)
    w = budget
    for i in range(len(f) - 1, -1, -1):  # if feature i improved capacity w, it is in
        if keep.get(i, w):
            chosen[i] = True
            w -= f[i].kib
    return KnapsackResult(dp[budget], chosen)
