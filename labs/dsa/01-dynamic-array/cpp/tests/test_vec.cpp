#include <cstdint>
#include <stdexcept>
#include <type_traits>

#include "check.h"
#include "vec.hpp"

using V = Vec<std::int32_t>;

TEST(push_pop_lifo)
{
	V v;

	for (std::int32_t i = 0; i < 10; i++)
		v.push_back(i * i);
	CHECK_EQ(v.size(), 10);
	for (std::int32_t i = 9; i >= 0; i--) {
		auto x = v.pop_back();
		CHECK(x && *x == i * i);
	}
	CHECK(!v.pop_back());
}

TEST(growth_is_geometric)
{
	V v;

	v.push_back(1);
	CHECK_EQ(v.capacity(), 4);
	for (std::int32_t i = 0; i < 100000; i++)
		v.push_back(i);
	CHECK_EQ(v.size(), 100001);
	// 4, 8, 16, ... 131072: 16 allocations. Growing by +1 would need 100001.
	CHECK(v.reallocs() <= 20);
	CHECK(v.capacity() >= v.size() && v.capacity() < 2 * v.size() + 4);
}

TEST(at_bounds)
{
	V v;

	CHECK(v.at(0) == nullptr);
	v.push_back(7);
	CHECK(v.at(0) != nullptr && *v.at(0) == 7);
	CHECK(v.at(1) == nullptr);
}

TEST(insert_and_remove_shift)
{
	V v;

	v.insert(0, 3); // [3]
	v.insert(0, 1); // [1 3]
	v.insert(1, 2); // [1 2 3]
	v.insert(3, 4); // [1 2 3 4]: i == size() appends
	CHECK_THROWS(v.insert(9, 0), std::out_of_range);
	CHECK_EQ(v.size(), 4);
	for (std::size_t i = 0; i < 4 && i < v.size(); i++)
		CHECK_EQ(v[i], (std::int32_t)i + 1);

	CHECK_EQ(v.remove(0), 1); // [2 3 4]
	CHECK_EQ(v.remove(2), 4); // [2 3]
	CHECK_THROWS(v.remove(2), std::out_of_range);
	CHECK_EQ(v.size(), 2);
	if (v.size() == 2) {
		CHECK_EQ(v[0], 2);
		CHECK_EQ(v[1], 3);
	}
}

TEST(many_inserts_at_front)
{
	V v;

	for (std::int32_t i = 0; i < 1000; i++)
		v.insert(0, i);
	CHECK_EQ(v.size(), 1000);
	for (std::size_t i = 0; i < v.size(); i++)
		if (v[i] != 999 - (std::int32_t)i) {
			CHECK_EQ(v[i], 999 - (std::int32_t)i);
			break;
		}
}

TEST(reserve_rejects_overflow)
{
	V v;

	v.push_back(42);
	// (max_size() + 2) elements * 4 bytes wraps around to 4 bytes. It must be refused
	// before anything is allocated, and v must be unchanged.
	CHECK_THROWS(v.reserve(V::max_size() + 2), std::length_error);
	CHECK(v.size() == 1 && v.data() != nullptr && v[0] == 42);
	v.reserve(2); // smaller than the capacity: nothing to do
	CHECK_EQ(v.capacity(), 4);
}

TEST(move_hands_over_the_buffer)
{
	V a;

	for (std::int32_t i = 0; i < 5; i++)
		a.push_back(i);
	std::int32_t *buf = a.data();
	V b = std::move(a); // no copy of the elements: the pointer moves
	CHECK(b.data() == buf && b.size() == 5);
	CHECK(a.data() == nullptr && a.size() == 0 && a.capacity() == 0);
	static_assert(!std::is_copy_constructible_v<V>, "two owners of one buffer would free it twice");
}

int main()
{
	RUN(push_pop_lifo);
	RUN(growth_is_geometric);
	RUN(at_bounds);
	RUN(insert_and_remove_shift);
	RUN(many_inserts_at_front);
	RUN(reserve_rejects_overflow);
	RUN(move_hands_over_the_buffer);
	return check_summary();
}
