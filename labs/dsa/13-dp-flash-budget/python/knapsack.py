"""Lab 7.1: pick firmware features that fit in a flash budget and maximise their value."""
from features import BitTable, KnapsackResult  # noqa: F401  (you will need them)

# TODO (Lab 7.1).
#
# dp = [0] * (budget + 1): dp[c] = best value with capacity c using the features so far.
# keep = BitTable(len(f), budget + 1): bit (i, c) set when feature i improved dp[c].
# For each feature i, for c from budget DOWN to f[i].kib (range(budget, kib - 1, -1)):
#   with_i = dp[c - kib] + value; if with_i > dp[c]: dp[c] = with_i and set bit (i, c).
#   Going down keeps dp[c - kib] the value WITHOUT feature i: going up would take a
#   feature twice.
# Then walk back: w = budget; for i from the last feature to the first, if bit (i, w) is
#   set, feature i is chosen and w -= f[i].kib.
# O(n * budget) time; memory: one dp row plus n * (budget + 1) bits.


def knapsack(f, budget):
    """Best total value of a subset with total kib <= budget, and that subset."""
    raise NotImplementedError("knapsack")
