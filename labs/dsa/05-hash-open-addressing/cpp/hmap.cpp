#include "hmap.hpp"

// TODO (Lab 3.1). put, get and erase all walk the same probe sequence, so write it once in find():
//
//     i = hash_(key, bits_);  then  i = (i + 1) & (cap_ - 1);  at most cap_ steps
//
//  - find: stop at an empty slot (key absent: record it in .empty) or a used slot with this
//          key (record it in .at). A deleted slot does NOT stop the walk: the key may be
//          further along. Remember the FIRST deleted slot in .first_deleted.
//  - put:  if the key exists, update it. Otherwise insert into the first deleted slot seen,
//          or else the empty slot that ended the walk. Refuse a new key (return false)
//          when used_ == max_used_.
//  - erase: mark the slot deleted (never empty: that would cut other keys' chains).
//  Keep used_ and deleted_ up to date.

HashMap::Found HashMap::find(std::uint32_t key) const
{
	(void)key;
	return {};
}

bool HashMap::put(std::uint32_t key, std::uint32_t value)
{
	(void)key;
	(void)value;
	return false;
}

std::optional<std::uint32_t> HashMap::get(std::uint32_t key) const
{
	(void)key;
	return std::nullopt;
}

bool HashMap::erase(std::uint32_t key)
{
	(void)key;
	return false;
}
