// 0/1 knapsack: pick firmware features that fit in a flash budget and maximise the total
// "value" (how much the product needs them). Each feature is in or out.
#ifndef KNAPSACK_HPP
#define KNAPSACK_HPP

#include <cstdint>
#include "span.hpp"
#include <string>
#include <vector>

struct Feature {
	std::string name;
	std::uint32_t kib = 0;   // flash cost
	std::uint32_t value = 0; // benefit
};

struct KnapsackResult {
	std::uint32_t value = 0;  // best total value
	std::vector<bool> chosen; // one flag per feature: the subset that reaches it
};

// Lab 7.1 (knapsack.cpp). Best total value of a subset with total kib <= budget.
// O(n * budget) time; memory: one dp row of budget + 1 values, plus n * (budget + 1) BITS
// to rebuild the choice (std::vector<bool> stores one bit per element).
KnapsackResult knapsack(lab::span<const Feature> f, std::uint32_t budget);

#endif
