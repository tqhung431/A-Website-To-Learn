#include <cstdint>
#include <fstream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include "check.h"
#include "knapsack.hpp"

static Feature F(std::uint32_t kib, std::uint32_t value)
{
	return { "f", kib, value };
}

// Is r.chosen a subset that fits and is worth exactly r.value?
static bool consistent(const std::vector<Feature> &f, std::uint32_t budget, const KnapsackResult &r)
{
	std::uint64_t kib = 0, v = 0;

	if (r.chosen.size() != f.size())
		return false;
	for (std::size_t i = 0; i < f.size(); i++)
		if (r.chosen[i]) {
			kib += f[i].kib;
			v += f[i].value;
		}
	return kib <= budget && v == r.value;
}

TEST(textbook_example)
{
	std::vector<Feature> f = { F(10, 60), F(20, 100), F(30, 120) };
	KnapsackResult r = knapsack(f, 50);

	CHECK_EQ(r.value, 220); // items 1 and 2, not the best ratio item 0
	CHECK(r.chosen == std::vector<bool>({ false, true, true }));
	CHECK(consistent(f, 50, r));
}

TEST(each_feature_at_most_once)
{
	std::vector<Feature> f = { F(10, 10) };
	KnapsackResult r = knapsack(f, 100);

	CHECK_EQ(r.value, 10); // an upward loop would take it 10 times
	CHECK(r.chosen[0]);
}

TEST(edge_cases)
{
	std::vector<Feature> big = { F(200, 99) };
	KnapsackResult r = knapsack(big, 100);

	CHECK_EQ(r.value, 0); // does not fit
	CHECK(!r.chosen[0]);
	CHECK_EQ(knapsack({}, 100).value, 0); // no features

	std::vector<Feature> f = { F(0, 7), F(5, 3) }; // the first costs nothing: always worth taking
	r = knapsack(f, 0);
	CHECK_EQ(r.value, 7);
	CHECK(r.chosen == std::vector<bool>({ true, false }));
	r = knapsack(f, 5);
	CHECK_EQ(r.value, 10);
	CHECK(r.chosen == std::vector<bool>({ true, true }));
}

static std::uint32_t brute(const std::vector<Feature> &f, std::uint32_t budget)
{
	std::uint32_t best = 0;

	for (std::uint32_t mask = 0; mask < (1u << f.size()); mask++) {
		std::uint64_t kib = 0, v = 0;

		for (std::size_t i = 0; i < f.size(); i++)
			if (mask & (1u << i)) {
				kib += f[i].kib;
				v += f[i].value;
			}
		if (kib <= budget && v > best)
			best = (std::uint32_t)v;
	}
	return best;
}

TEST(matches_brute_force)
{
	std::mt19937 rng(41);
	int bad = 0;

	for (int round = 0; round < 300; round++) {
		std::vector<Feature> f(rng() % 15 + 1);
		std::uint32_t budget = rng() % 300;

		for (Feature &x : f)
			x = F(rng() % 120, rng() % 100);
		KnapsackResult r = knapsack(f, budget);
		if (r.value != brute(f, budget) || !consistent(f, budget, r))
			bad++;
	}
	CHECK_EQ(bad, 0);
}

TEST(sample_features)
{
	std::ifstream in("../samples/features.txt");
	std::vector<Feature> f;
	std::string line;

	CHECK(in.good());
	while (std::getline(in, line)) {
		std::istringstream ls(line);
		Feature x;

		if (!line.empty() && line[0] != '#' && ls >> x.name >> x.kib >> x.value)
			f.push_back(x);
	}
	CHECK_EQ(f.size(), 13);
	KnapsackResult r = knapsack(f, 1024);
	CHECK_EQ(r.value, 565);
	CHECK(consistent(f, 1024, r));
}

int main()
{
	RUN(textbook_example);
	RUN(each_feature_at_most_once);
	RUN(edge_cases);
	RUN(matches_brute_force);
	RUN(sample_features);
	return check_summary();
}
