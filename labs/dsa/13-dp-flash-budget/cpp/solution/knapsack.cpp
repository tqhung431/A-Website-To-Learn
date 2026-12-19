#include "knapsack.hpp"

KnapsackResult knapsack(lab::span<const Feature> f, std::uint32_t budget)
{
	const std::size_t row = std::size_t{ budget } + 1;
	std::vector<std::uint32_t> dp(row, 0);   // dp[c] = best value with capacity c so far
	std::vector<bool> keep(f.size() * row);  // bit (i, c): feature i improved dp[c]
	KnapsackResult r{ 0, std::vector<bool>(f.size()) };

	for (std::size_t i = 0; i < f.size(); i++) {
		// Go DOWN so that dp[c - kib] still holds the value WITHOUT feature i: going up
		// would let one feature be taken twice.
		for (std::uint32_t c = budget; c >= f[i].kib; c--) {
			std::uint32_t with = dp[c - f[i].kib] + f[i].value;

			if (with > dp[c]) {
				dp[c] = with;
				keep[i * row + c] = true;
			}
			if (c == 0)
				break; // kib == 0: avoid wrapping c below 0
		}
	}
	// Walk back from the last feature: if feature i improved capacity w, it is in.
	std::uint32_t w = budget;
	for (std::size_t i = f.size(); i-- > 0;) {
		r.chosen[i] = keep[i * row + w];
		if (r.chosen[i])
			w -= f[i].kib;
	}
	r.value = dp[budget];
	return r;
}
