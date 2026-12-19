#include <array>
#include <random>
#include <vector>

#include "check.h"
#include "search.hpp"

static constexpr std::array<std::int32_t, 8> sorted = { -7, -2, 0, 3, 3, 8, 15, 42 };

TEST(linear_finds_every_element)
{
	for (std::int32_t x : sorted) {
		auto r = linear_search(sorted, x);
		CHECK(r && sorted[*r] == x);
	}
	CHECK(!linear_search(sorted, 5));
}

TEST(binary_finds_every_element)
{
	for (std::int32_t x : sorted) {
		auto r = binary_search(sorted, x);
		CHECK(r && *r < sorted.size() && sorted[*r] == x);
	}
}

TEST(binary_missing_keys)
{
	// below the first, between elements, above the last
	CHECK(!binary_search(sorted, -100));
	CHECK(!binary_search(sorted, 1));
	CHECK(!binary_search(sorted, 100));
}

TEST(binary_edge_sizes)
{
	std::int32_t one = 9;

	CHECK(!binary_search({}, 9)); // empty span must not be read
	CHECK(binary_search({ &one, 1 }, 9) == std::optional<std::size_t>(0));
	CHECK(!binary_search({ &one, 1 }, 8));
}

TEST(binary_matches_linear_on_random_data)
{
	std::vector<std::int32_t> a(1000);
	std::mt19937 rng(1);

	a[0] = rng() % 10;
	for (std::size_t i = 1; i < a.size(); i++)
		a[i] = a[i - 1] + 1 + rng() % 5; // strictly increasing
	for (std::int32_t key = -5; key < a.back() + 5; key++) {
		auto l = linear_search(a, key), b = binary_search(a, key);
		if (l != b) {
			CHECK_EQ(b.value_or(-1), l.value_or(-1));
			break;
		}
	}
}

// A binary search only looks where a SORTED array could hold the key. Break the order on
// purpose: put the biggest value at the front (or the smallest at the back). A binary
// search always steps away from it and answers "not found"; a scan finds it.
TEST(binary_does_not_scan)
{
	std::vector<std::int32_t> a(1024);

	for (std::size_t i = 0; i < a.size(); i++)
		a[i] = static_cast<std::int32_t>(2 * i);
	a.front() = INT32_MAX;
	CHECK(!binary_search(a, INT32_MAX)); // found it: that was a linear scan
	a.front() = 0;
	a.back() = INT32_MIN;
	CHECK(!binary_search(a, INT32_MIN));
}

int main()
{
	RUN(linear_finds_every_element);
	RUN(binary_finds_every_element);
	RUN(binary_missing_keys);
	RUN(binary_edge_sizes);
	RUN(binary_matches_linear_on_random_data);
	RUN(binary_does_not_scan);
	return check_summary();
}
