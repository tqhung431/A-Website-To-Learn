// Given code: bucket choice, statistics and clear().
#include "symtab.hpp"

std::size_t SymTab::bucket_index(std::string_view name) const
{
	// symtab_size is a power of two: keep the low bits. FNV-1a mixes well enough for
	// that; for a weaker hash you would fold the high bits in first.
	return fnv1a(name) & (symtab_size - 1);
}

SymTab::Stats SymTab::stats() const
{
	Stats st;

	for (const Sym *first : buckets_) {
		std::size_t n = 0;

		for (const Sym *p = first; p; p = p->next)
			n++;
		if (n == 0)
			st.empty++;
		if (n > st.longest)
			st.longest = n;
	}
	return st;
}

void SymTab::clear()
{
	buckets_.fill(nullptr);
	all_.clear(); // the unique_ptrs free every Sym
}
