#include "symbols.hpp"

// TODO (Lab 6.2).
//
// sym_less: compare addresses first, then names.
//
// sym_lookup: ub = partition_point(t.size(), "t[i].addr <= addr") (a lambda capturing t and
//   addr by reference). ub == 0: std::nullopt.
//   The answer's address is t[ub-1].addr; find the FIRST symbol with that address with a
//   second partition_point over [0, ub) using "t[i].addr < that address".
//   size = t[ub].addr - answer address if ub < t.size(), else 0.

bool sym_less(const Sym &a, const Sym &b)
{
	(void)a;
	(void)b;
	return false;
}

std::optional<Lookup> sym_lookup(std::span<const Sym> t, std::uint64_t addr)
{
	(void)t;
	(void)addr;
	return std::nullopt;
}
