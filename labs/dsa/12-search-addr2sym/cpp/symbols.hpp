// Resolve code addresses to "function+offset/size", like the kernel's %pS and
// kallsyms_lookup(), from an `nm` / System.map style symbol list.
#ifndef SYMBOLS_HPP
#define SYMBOLS_HPP

#include <cstdint>
#include <istream>
#include <optional>
#include "span.hpp"
#include <string>
#include <vector>

// Angle brackets: search -Isolution (make SOL=1) before this folder.
#include <partition_point.hpp>

struct Sym {
	std::uint64_t addr = 0;
	char type = 'T'; // nm type letter: T/t = code, D/d = data, ...
	std::string name;
};

// Lab 6.2 (search.cpp). Order for std::sort: by address, then by name.
bool sym_less(const Sym &a, const Sym &b);

struct Lookup {
	const Sym *sym;
	std::uint64_t offset; // addr - sym->addr
	std::uint64_t size;   // next larger address - sym->addr, or 0 for the last address
};

// Lab 6.2 (search.cpp). The symbol containing addr in a table sorted with sym_less: the one
// with the largest address <= addr; when several share that address, the first of them
// (by name). std::nullopt if addr is below the first symbol.
std::optional<Lookup> sym_lookup(lab::span<const Sym> t, std::uint64_t addr);

// Given (symbols_common.cpp): lines "ADDR TYPE NAME"; keeps T/t/W/w only.
std::vector<Sym> symtab_load(std::istream &in);

#endif
