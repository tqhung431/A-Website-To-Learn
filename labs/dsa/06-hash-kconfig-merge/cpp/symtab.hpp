#ifndef SYMTAB_HPP
#define SYMTAB_HPP

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

// Angle brackets: search -Isolution (make SOL=1) before this folder.
#include <hlist.hpp>

inline constexpr unsigned symtab_bits = 9; // 512 buckets: about 2 symbols per bucket for a big defconfig
inline constexpr std::size_t symtab_size = std::size_t{ 1 } << symtab_bits;

// One Kconfig symbol, e.g. name "CONFIG_VFAT_FS", value "y".
struct Sym {
	std::string name;
	std::string value;      // "y", "m", "n" (from "# ... is not set"), or a literal
	Sym *next = nullptr;    // next in its hash bucket
	Sym **pprev = nullptr;  // the pointer that points to this Sym
};

// 32-bit FNV-1a of a string.
std::uint32_t fnv1a(std::string_view s);

enum class SetResult { added, replaced, unchanged };

class SymTab {
public:
	SymTab() = default;
	SymTab(const SymTab &) = delete; // the buckets point into the Syms: no copies
	SymTab &operator=(const SymTab &) = delete;

	const Sym *find(std::string_view name) const;

	// Set name = value, copying both strings. added: a new symbol (it goes to the end of
	// all()); replaced: an existing value was changed (the symbol keeps its place);
	// unchanged: it already had exactly this value.
	SetResult set(std::string_view name, std::string_view value);

	std::size_t count() const { return all_.size(); }

	// Every symbol, in the order it was first set. The vector OWNS them.
	const std::vector<std::unique_ptr<Sym>> &all() const { return all_; }

	// Given (symtab_common.cpp):
	std::size_t bucket_index(std::string_view name) const;
	const Sym *bucket_first(std::size_t i) const { return buckets_[i]; }
	struct Stats {
		std::size_t longest = 0, empty = 0;
	};
	Stats stats() const;
	void clear();

private:
	std::array<Sym *, symtab_size> buckets_{};
	std::vector<std::unique_ptr<Sym>> all_;
};

#endif
