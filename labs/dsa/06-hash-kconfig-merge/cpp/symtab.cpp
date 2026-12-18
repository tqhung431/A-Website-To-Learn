#include "symtab.hpp"

std::uint32_t fnv1a(std::string_view s)
{
	// TODO (Lab 3.2): 32-bit FNV-1a.
	//   h = 2166136261; for each byte: h ^= byte; h *= 16777619;
	// A plain char may be signed: convert each byte to unsigned char first.
	(void)s;
	return 0;
}

const Sym *SymTab::find(std::string_view name) const
{
	// TODO (Lab 3.2): walk the bucket buckets_[bucket_index(name)] through ->next.
	(void)name;
	return nullptr;
}

SetResult SymTab::set(std::string_view name, std::string_view value)
{
	// TODO (Lab 3.2):
	//  - existing symbol: unchanged if the value is the same, else copy the new value in;
	//  - new symbol: std::make_unique<Sym>(), copy name and value (a string_view does not
	//    own its characters!), link it into its bucket with hlist_add_head, then move the
	//    unique_ptr to the end of all_.
	(void)name;
	(void)value;
	return SetResult::unchanged;
}
