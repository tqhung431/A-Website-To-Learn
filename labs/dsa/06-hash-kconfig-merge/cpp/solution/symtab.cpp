#include "symtab.hpp"

std::uint32_t fnv1a(std::string_view s)
{
	std::uint32_t h = 2166136261u; // FNV offset basis

	for (char c : s) {
		h ^= static_cast<unsigned char>(c); // a plain char may be signed: 0xff must stay 0xff
		h *= 16777619u;                     // FNV prime
	}
	return h;
}

const Sym *SymTab::find(std::string_view name) const
{
	for (const Sym *s = buckets_[bucket_index(name)]; s; s = s->next)
		if (s->name == name)
			return s;
	return nullptr;
}

SetResult SymTab::set(std::string_view name, std::string_view value)
{
	if (Sym *s = const_cast<Sym *>(find(name))) { // ours: the table owns it
		if (s->value == value)
			return SetResult::unchanged;
		s->value = value; // copies
		return SetResult::replaced;
	}

	auto s = std::make_unique<Sym>();
	s->name = name;
	s->value = value;
	hlist_add_head(*s, buckets_[bucket_index(name)]);
	all_.push_back(std::move(s)); // the Sym itself does not move: bucket pointers stay valid
	return SetResult::added;
}
