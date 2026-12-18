#include "hmap.hpp"

HashMap::Found HashMap::find(std::uint32_t key) const
{
	Found f;
	std::uint32_t i = hash_(key, bits_);

	for (std::uint32_t n = 0; n < cap_; n++, i = (i + 1) & (cap_ - 1)) {
		const Slot &s = slots_[i];

		if (s.state == SlotState::empty) {
			f.empty = i;
			return f;
		}
		if (s.state == SlotState::deleted) {
			if (!f.first_deleted)
				f.first_deleted = i;
			continue; // the key may live past a tombstone
		}
		if (s.key == key) {
			f.at = i;
			return f;
		}
	}
	return f; // walked the whole table: no empty slot left
}

bool HashMap::put(std::uint32_t key, std::uint32_t value)
{
	Found f = find(key);
	std::uint32_t i;

	if (f.at) {
		slots_[*f.at].value = value;
		return true;
	}
	if (used_ == max_used_)
		return false;
	if (f.first_deleted) {
		i = *f.first_deleted; // reuse a tombstone: shortens future searches
		deleted_--;
	} else if (f.empty) {
		i = *f.empty;
	} else {
		return false; // cannot happen while used_ < max_used_ < cap_
	}
	slots_[i] = { key, value, SlotState::used };
	used_++;
	return true;
}

std::optional<std::uint32_t> HashMap::get(std::uint32_t key) const
{
	Found f = find(key);

	if (!f.at)
		return std::nullopt;
	return slots_[*f.at].value;
}

bool HashMap::erase(std::uint32_t key)
{
	Found f = find(key);

	if (!f.at)
		return false;
	slots_[*f.at].state = SlotState::deleted;
	used_--;
	deleted_++;
	return true;
}
