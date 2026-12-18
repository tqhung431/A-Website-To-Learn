#include <array>
#include <cstdint>
#include <limits>
#include <random>
#include <stdexcept>

#include "check.h"
#include "hmap.hpp"

static std::array<Slot, 256> storage;

TEST(constructor_checks_capacity)
{
	std::array<Slot, 12> s;

	CHECK_THROWS(HashMap(std::span(s), hash_golden), std::invalid_argument); // 12: not a power of two
	CHECK_THROWS(HashMap(std::span(s).first(2), hash_golden), std::invalid_argument);
}

TEST(put_get_update)
{
	HashMap m(storage, hash_golden);

	CHECK(!m.get(42));
	CHECK(m.put(42, 1));
	CHECK(m.put(7, 2));
	CHECK(m.get(42) == 1u);
	CHECK(m.put(42, 99)); // update, not a second entry
	CHECK(m.get(42) == 99u);
	CHECK_EQ(m.used(), 2);
	CHECK(m.get(7));
}

TEST(any_key_value_is_allowed)
{
	HashMap m(storage, hash_golden);
	constexpr std::uint32_t max = std::numeric_limits<std::uint32_t>::max();

	CHECK(!m.get(0)); // empty slots hold key 0: must not match
	CHECK(m.put(0, 10));
	CHECK(m.put(max, 20));
	CHECK(m.get(0) == 10u);
	CHECK(m.get(max) == 20u);
}

// With hash_identity and 16 slots, keys 3, 19, 35 all start at slot 3.
TEST(collisions_and_tombstones)
{
	std::array<Slot, 16> s;
	HashMap m(s, hash_identity);

	CHECK(m.put(3, 30));
	CHECK(m.put(19, 190));
	CHECK(m.put(35, 350));
	CHECK(s[3].key == 3 && s[4].key == 19 && s[5].key == 35);

	CHECK(m.erase(19));
	CHECK(s[4].state == SlotState::deleted);
	CHECK(!m.get(19));
	CHECK(m.get(35) == 350u); // found PAST the tombstone
	CHECK(!m.erase(19));
	CHECK_EQ(m.used(), 2);
	CHECK_EQ(m.deleted(), 1);

	CHECK(m.put(51, 510)); // new key reuses the tombstone at 4
	CHECK(s[4].state == SlotState::used && s[4].key == 51);
	CHECK_EQ(m.deleted(), 0);
	CHECK(m.put(35, 351)); // update must not create a duplicate
	CHECK_EQ(m.used(), 3);
	CHECK(m.get(35) == 351u);
}

TEST(probe_wraps_around_the_end)
{
	std::array<Slot, 8> s;
	HashMap m(s, hash_identity);

	CHECK(m.put(7, 1));  // slot 7
	CHECK(m.put(15, 2)); // slot 7 taken: wraps to slot 0
	CHECK(s[0].state == SlotState::used && s[0].key == 15);
	CHECK(m.get(15) == 2u);
}

TEST(load_limit)
{
	std::array<Slot, 16> s;
	HashMap m(s, hash_golden);

	CHECK_EQ(m.max_used(), 12);
	for (std::uint32_t k = 0; k < 12; k++)
		CHECK(m.put(k * 1000, k));
	CHECK(!m.put(5, 5));
	CHECK(m.put(0, 77)); // updating an existing key still works
	CHECK(m.erase(3000));
	CHECK(m.put(5, 5)); // room again
}

// Lookups must terminate even if only tombstones and used slots remain.
TEST(table_without_empty_slots)
{
	std::array<Slot, 4> s;
	HashMap m(s, hash_identity);

	for (std::uint32_t k = 0; k < 3; k++)
		m.put(k, k);
	m.erase(0);
	m.put(3, 3); // goes to slot 3: now no empty slot at all
	CHECK(!m.get(0));
	CHECK(!m.get(4));
	CHECK(m.probes(4) <= 4);
}

// Random operations checked against a plain array "model".
TEST(matches_reference_model)
{
	constexpr int keys = 300, ops = 100000;
	static std::array<std::uint32_t, keys> model_val;
	static std::array<bool, keys> model_has;
	HashMap m(storage, hash_golden);
	std::mt19937 rng(7);
	int mismatches = 0;

	for (int op = 0; op < ops && mismatches < 5; op++) {
		std::uint32_t k = rng() % keys, key = k * 64u, v = rng();
		unsigned r = rng() % 3;

		if (r == 0) {
			if (m.put(key, v)) {
				model_val[k] = v;
				model_has[k] = true;
			} else if (model_has[k]) { // refusing an UPDATE is a bug
				mismatches++;
				CHECK(!"put refused an existing key");
			}
		} else if (r == 1) {
			if (m.erase(key) != model_has[k]) {
				mismatches++;
				CHECK_EQ(!model_has[k], model_has[k]);
			}
			model_has[k] = false;
		} else {
			auto got = m.get(key);

			if (got.has_value() != model_has[k] || (got && *got != model_val[k])) {
				mismatches++;
				CHECK_EQ(got.has_value(), model_has[k]);
			}
		}
	}
	CHECK_EQ(mismatches, 0);
	CHECK(m.used() <= m.max_used());
}

TEST(golden_hash_spreads_aligned_keys)
{
	HashMap m(storage, hash_golden);
	std::uint32_t total = 0;

	for (std::uint32_t k = 0; k < 128; k++) // keys 0, 64, 128, ...: like aligned addresses
		m.put(k * 64, k);
	CHECK_EQ(m.used(), 128);
	for (std::uint32_t k = 0; k < 128; k++)
		total += m.probes(k * 64);
	CHECK(total < 128 * 2); // fewer than 2 probes per key on average
}

int main()
{
	RUN(constructor_checks_capacity);
	RUN(put_get_update);
	RUN(any_key_value_is_allowed);
	RUN(collisions_and_tombstones);
	RUN(probe_wraps_around_the_end);
	RUN(load_limit);
	RUN(table_without_empty_slots);
	RUN(matches_reference_model);
	RUN(golden_hash_spreads_aligned_keys);
	return check_summary();
}
