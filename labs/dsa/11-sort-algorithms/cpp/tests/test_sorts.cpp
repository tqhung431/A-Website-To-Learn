#include <algorithm>
#include <cstdint>
#include <memory>
#include <numeric>
#include <random>
#include <string>
#include <vector>

#include "check.h"

// The reference the tests compare against. Defined before the poison below.
template <typename V>
static void reference_sort(V &v)
{
	std::sort(v.begin(), v.end());
}

// The library sorts and heaps are what you write here, so sorts.hpp may not use them:
// using one is a compile error ("attempt to use poisoned").
#pragma GCC poison sort stable_sort partial_sort nth_element inplace_merge
#pragma GCC poison make_heap push_heap pop_heap sort_heap priority_queue
#include "sorts.hpp"

static std::mt19937 rng(31);
static unsigned long ncmp;

// The comparison every test passes: counts calls.
struct CountingLess {
	template <typename A>
	bool operator()(const A &x, const A &y) const
	{
		ncmp++;
		return x < y;
	}
};

struct Rec {
	std::uint8_t key;  // only 10 distinct keys: lots of ties
	std::uint32_t seq; // original position
};

enum class Algo { insertion, merge, heap };

template <typename T, typename Less>
static void run_sort(Algo algo, std::vector<T> &a, Less less)
{
	if (algo == Algo::insertion) {
		isort(std::span(a), less);
	} else if (algo == Algo::merge) {
		std::vector<T> buf(a.size()); // exactly n: ASan checks the bounds
		msort(std::span(a), std::span(buf), less);
	} else {
		hsort(std::span(a), less);
	}
}

// Sort each pattern and compare against the library sort.
static int check_patterns(Algo algo, std::size_t maxn)
{
	static const std::size_t sizes[] = { 0, 1, 2, 3, 7, 64, 1000, 4097 };
	int bad = 0;

	for (std::size_t n : sizes) {
		if (n > maxn)
			continue;
		for (int pat = 0; pat < 5; pat++) {
			std::vector<std::uint32_t> a(n);

			for (std::size_t i = 0; i < n; i++)
				a[i] = pat == 0 ? (std::uint32_t)rng() :          // random
				       pat == 1 ? (std::uint32_t)i :              // sorted
				       pat == 2 ? (std::uint32_t)(n - i) :        // reversed
				       pat == 3 ? 42u :                           // all equal
				       (std::uint32_t)(i < n / 2 ? i : n - i);    // organ pipe
			std::vector<std::uint32_t> want = a;
			reference_sort(want);
			run_sort(algo, a, CountingLess{});
			if (a != want)
				bad++;
		}
	}
	return bad;
}

static bool stable(Algo algo)
{
	std::vector<Rec> r(2000);

	for (std::uint32_t i = 0; i < r.size(); i++)
		r[i] = { (std::uint8_t)(rng() % 10), i };
	run_sort(algo, r, [](const Rec &x, const Rec &y) { return x.key < y.key; });
	for (std::size_t i = 1; i < r.size(); i++)
		if (r[i - 1].key > r[i].key || (r[i - 1].key == r[i].key && r[i - 1].seq > r[i].seq))
			return false;
	return true;
}

// Strings own heap memory: a sort that copies bytes instead of moving would corrupt them
// (ASan), and a sort that copies objects would not compile for unique_ptr below.
static bool strings_and_move_only(Algo algo)
{
	std::vector<std::string> s(300);
	std::vector<std::unique_ptr<int>> p(300);

	for (std::size_t i = 0; i < s.size(); i++) {
		s[i] = "a string long enough to live on the heap #" + std::to_string(rng() % 1000);
		p[i] = std::make_unique<int>((int)(rng() % 1000));
	}
	std::vector<std::string> want = s;
	reference_sort(want);
	run_sort(algo, s, std::less<>{});
	run_sort(algo, p, [](const auto &x, const auto &y) { return *x < *y; });
	return s == want &&
	       std::is_sorted(p.begin(), p.end(), [](const auto &x, const auto &y) { return *x < *y; }) &&
	       std::all_of(p.begin(), p.end(), [](const auto &x) { return x != nullptr; });
}

TEST(insertion_sort)
{
	std::vector<std::uint32_t> a(1000);

	CHECK_EQ(check_patterns(Algo::insertion, 1000), 0);
	CHECK(stable(Algo::insertion));
	CHECK(strings_and_move_only(Algo::insertion));
	std::iota(a.begin(), a.end(), 0u);
	ncmp = 0;
	isort(std::span(a), CountingLess{});
	CHECK_EQ(ncmp, 999); // already sorted: one comparison per element
}

TEST(merge_sort)
{
	std::vector<std::uint32_t> a(1 << 16), buf(1 << 16);
	unsigned long limit = (1ul << 16) * 16; // n * log2(n)

	CHECK_EQ(check_patterns(Algo::merge, 1u << 20), 0);
	CHECK(stable(Algo::merge));
	CHECK(strings_and_move_only(Algo::merge));
	for (auto &x : a)
		x = (std::uint32_t)rng();
	ncmp = 0;
	msort(std::span(a), std::span(buf), CountingLess{});
	CHECK(std::is_sorted(a.begin(), a.end()));
	CHECK(ncmp > 0 && ncmp <= limit);
}

TEST(heap_sort)
{
	std::vector<std::uint32_t> a(1 << 16);
	unsigned long limit = 2 * (1ul << 16) * 16; // 2 n log2(n): two compares per level

	CHECK_EQ(check_patterns(Algo::heap, 1u << 20), 0);
	CHECK(strings_and_move_only(Algo::heap));
	for (int pat = 0; pat < 2; pat++) {
		for (std::size_t i = 0; i < a.size(); i++)
			a[i] = pat ? (std::uint32_t)i : (std::uint32_t)rng();
		ncmp = 0;
		hsort(std::span(a), CountingLess{});
		CHECK(std::is_sorted(a.begin(), a.end()));
		CHECK(ncmp > 0 && ncmp <= limit); // no worst case, unlike quicksort
	}
}

int main()
{
	RUN(insertion_sort);
	RUN(merge_sort);
	RUN(heap_sort);
	return check_summary();
}
