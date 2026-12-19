#include "symbols.hpp"

bool sym_less(const Sym &a, const Sym &b)
{
	if (a.addr != b.addr)
		return a.addr < b.addr;
	return a.name < b.name;
}

std::optional<Lookup> sym_lookup(lab::span<const Sym> t, std::uint64_t addr)
{
	std::size_t ub = partition_point(t.size(), [&](std::size_t i) { return t[i].addr <= addr; });

	if (ub == 0)
		return std::nullopt; // below the first symbol
	std::uint64_t at = t[ub - 1].addr;
	std::size_t first = partition_point(ub, [&](std::size_t i) { return t[i].addr < at; });
	return Lookup{ &t[first], addr - at, ub < t.size() ? t[ub].addr - at : 0 };
}
