#include <algorithm>
#include <cstdint>
#include <fstream>
#include <random>
#include <string>
#include <vector>

#include "check.h"
#include "symbols.hpp"

static unsigned long calls;

// true for i < k. A correct search needs at most 65 calls. After 200 the search has gone
// wrong (e.g. lo + hi overflowed and lo moved backwards): answer false from then on so
// that hi shrinks and the loop ends instead of hanging the test.
static auto below(std::size_t k)
{
	return [k](std::size_t i) { return ++calls <= 200 && i < k; };
}

TEST(partition_point_small)
{
	for (std::size_t n = 0; n < 20; n++)
		for (std::size_t k = 0; k <= n; k++) {
			calls = 0;
			CHECK_EQ(partition_point(n, below(k)), k);
		}
}

// A "virtual array" of almost SIZE_MAX elements: only the predicate exists.
TEST(partition_point_huge_n)
{
	const std::size_t n = SIZE_MAX - 3;
	const std::size_t ks[] = { 0, 1, SIZE_MAX / 2, SIZE_MAX / 2 + 7, n - 1, n };

	for (std::size_t k : ks) {
		calls = 0;
		CHECK(partition_point(n, below(k)) == k);
		CHECK(calls <= 65); // log2(2^64) + 1
	}
}

TEST(sym_less_orders_64bit_addresses)
{
	Sym a{ 0x0000000000001000, 'T', "low" };
	Sym b{ 0xffff800008000000, 'T', "high" };
	Sym c{ 0x0000000100001000, 'T', "above_4g" }; // differs from a by 2^32
	Sym d{ 0xffff800008000000, 'T', "alias" };

	CHECK(sym_less(a, b) && !sym_less(b, a));
	CHECK(sym_less(a, c) && !sym_less(c, a));
	CHECK(sym_less(d, b)); // same address: "alias" < "high"
	CHECK(!sym_less(b, b));
}

TEST(lookup_edges)
{
	std::vector<Sym> s = {
		{ 0x1000, 'T', "first" },
		{ 0x1040, 'T', "__memcpy" },
		{ 0x1040, 'T', "memcpy" }, // alias at the same address
		{ 0x1100, 'T', "last" },
	};

	CHECK(!sym_lookup(s, 0x0fff));
	auto r = sym_lookup(s, 0x1000);
	CHECK(r && r->sym == &s[0] && r->offset == 0 && r->size == 0x40);
	r = sym_lookup(s, 0x103f);
	CHECK(r && r->sym == &s[0] && r->offset == 0x3f);
	r = sym_lookup(s, 0x1044);
	CHECK(r && r->sym == &s[1]); // the first name at that address
	CHECK(r && r->offset == 4 && r->size == 0xc0);
	r = sym_lookup(s, 0x1180);
	CHECK(r && r->sym == &s[3] && r->offset == 0x80 && r->size == 0); // last: size unknown
	CHECK(!sym_lookup(std::span(s).first(0), 0x1000));
}

TEST(sample_system_map)
{
	std::ifstream f("../samples/System.map");

	CHECK(f.good());
	if (!f)
		return;
	std::vector<Sym> t = symtab_load(f);
	CHECK_EQ(t.size(), 53); // the two data symbols are skipped
	std::sort(t.begin(), t.end(), sym_less);
	CHECK(std::is_sorted(t.begin(), t.end(), [](const Sym &a, const Sym &b) { return a.addr < b.addr; }));
	auto r = sym_lookup(t, 0xffff80000800231c); // pc from samples/oops.txt
	CHECK(r && r->sym->name == "mydrv_read_reg");
	CHECK(r && r->offset == 0x1c && r->size == 0x2c0);
	r = sym_lookup(t, 0xffff800008000b40);
	CHECK(r && r->sym->name == "__memcpy");
}

// Random tables against a linear scan.
TEST(matches_linear_scan)
{
	std::vector<Sym> s(5000);
	std::mt19937 rng(37);
	int bad = 0;

	for (Sym &x : s) {
		x.addr = 0xffff800008000000 + (std::uint64_t)(rng() % 200000) * 4;
		x.name = "f" + std::to_string(rng() % 1000);
	}
	std::sort(s.begin(), s.end(), sym_less);
	for (int q = 0; q < 20000; q++) {
		std::uint64_t a = 0xffff800008000000 + (std::uint64_t)(rng() % 820000) - 1000, want_size = 0;
		const Sym *want = nullptr;

		for (const Sym &x : s) // largest address <= a; first among equals
			if (x.addr <= a && (!want || x.addr > want->addr))
				want = &x;
		for (const Sym &x : s)
			if (want && x.addr > want->addr) {
				want_size = x.addr - want->addr;
				break;
			}
		auto r = sym_lookup(s, a);
		if (r.has_value() != (want != nullptr) ||
		    (r && (r->sym != want || r->offset != a - want->addr || r->size != want_size)))
			bad++;
	}
	CHECK_EQ(bad, 0);
}

int main()
{
	RUN(partition_point_small);
	RUN(partition_point_huge_n);
	RUN(sym_less_orders_64bit_addresses);
	RUN(lookup_edges);
	RUN(sample_system_map);
	RUN(matches_linear_scan);
	return check_summary();
}
