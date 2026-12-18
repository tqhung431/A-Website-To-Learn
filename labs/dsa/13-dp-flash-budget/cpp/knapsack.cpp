#include "knapsack.hpp"

// TODO (Lab 7.1).
//
// dp[c] = best value with capacity c using the features processed so far; start at 0.
// For each feature i, for c from budget DOWN to f[i].kib:
//     if dp[c - kib] + value > dp[c]: update dp[c] and set keep[i * (budget + 1) + c].
// Why down? dp[c - kib] must still be the value from BEFORE feature i.
// Careful with c unsigned when kib == 0: "c >= 0" is always true.
//
// Reconstruct: w = budget; for i = n-1 down to 0: chosen[i] = keep[i * (budget + 1) + w];
// if chosen, w -= kib. The best value is dp[budget].

KnapsackResult knapsack(std::span<const Feature> f, std::uint32_t budget)
{
	(void)budget;
	return { 0, std::vector<bool>(f.size()) };
}
