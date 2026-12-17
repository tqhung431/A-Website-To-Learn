#include <errno.h>
#include <stdint.h>

#include "check.h"
#include "vec.h"

TEST(push_pop_lifo)
{
	struct vec v;
	int32_t x = 0;

	vec_init(&v);
	for (int32_t i = 0; i < 10; i++)
		CHECK_EQ(vec_push(&v, i * i), 0);
	CHECK_EQ(v.len, 10);
	for (int32_t i = 9; i >= 0; i--) {
		CHECK_EQ(vec_pop(&v, &x), 0);
		CHECK_EQ(x, i * i);
	}
	CHECK_EQ(vec_pop(&v, &x), -ENOENT);
	vec_free(&v);
}

TEST(growth_is_geometric)
{
	struct vec v;

	vec_init(&v);
	CHECK_EQ(vec_push(&v, 1), 0);
	CHECK_EQ(v.cap, 4);
	for (int32_t i = 0; i < 100000; i++)
		if (vec_push(&v, i) != 0)
			break;
	CHECK_EQ(v.len, 100001);
	/* 4, 8, 16, ... 131072: 16 allocations. Growing by +1 would need 100001. */
	CHECK(v.reallocs <= 20);
	CHECK(v.cap >= v.len && v.cap < 2 * v.len + 4);
	vec_free(&v);
	CHECK(v.data == NULL && v.len == 0 && v.cap == 0);
}

TEST(at_bounds)
{
	struct vec v;

	vec_init(&v);
	CHECK(vec_at(&v, 0) == NULL);
	vec_push(&v, 7);
	CHECK(vec_at(&v, 0) != NULL && *vec_at(&v, 0) == 7);
	CHECK(vec_at(&v, 1) == NULL);
	vec_free(&v);
}

TEST(insert_and_remove_shift)
{
	struct vec v;
	int32_t x = 0;

	vec_init(&v);
	CHECK_EQ(vec_insert(&v, 0, 3), 0); /* [3] */
	CHECK_EQ(vec_insert(&v, 0, 1), 0); /* [1 3] */
	CHECK_EQ(vec_insert(&v, 1, 2), 0); /* [1 2 3] */
	CHECK_EQ(vec_insert(&v, 3, 4), 0); /* [1 2 3 4]: i == len appends */
	CHECK_EQ(vec_insert(&v, 9, 0), -EINVAL);
	CHECK_EQ(v.len, 4);
	for (size_t i = 0; i < 4 && i < v.len; i++)
		CHECK_EQ(v.data[i], (int32_t)i + 1);

	CHECK_EQ(vec_remove(&v, 0, &x), 0); /* [2 3 4] */
	CHECK_EQ(x, 1);
	CHECK_EQ(vec_remove(&v, 2, NULL), 0); /* [2 3] */
	CHECK_EQ(vec_remove(&v, 2, NULL), -EINVAL);
	CHECK_EQ(v.len, 2);
	if (v.len == 2) {
		CHECK_EQ(v.data[0], 2);
		CHECK_EQ(v.data[1], 3);
	}
	vec_free(&v);
}

TEST(many_inserts_at_front)
{
	struct vec v;

	vec_init(&v);
	for (int32_t i = 0; i < 1000; i++)
		if (vec_insert(&v, 0, i) != 0) {
			CHECK_EQ(vec_insert(&v, 0, i), 0);
			break;
		}
	for (size_t i = 0; i < v.len; i++)
		if (v.data[i] != 999 - (int32_t)i) {
			CHECK_EQ(v.data[i], 999 - (int32_t)i);
			break;
		}
	vec_free(&v);
}

TEST(reserve_rejects_overflow)
{
	struct vec v;

	vec_init(&v);
	vec_push(&v, 42);
	/* (SIZE_MAX / 4 + 2) elements * 4 bytes wraps around to 4 bytes: a naive
	 * realloc() would "succeed" with a tiny buffer. It must fail instead. */
	CHECK_EQ(vec_reserve(&v, SIZE_MAX / sizeof(int32_t) + 2), -ENOMEM);
	CHECK(v.len == 1 && v.data != NULL && v.data[0] == 42);
	CHECK_EQ(vec_reserve(&v, 2), 0); /* smaller than cap: no-op */
	CHECK_EQ(v.cap, 4);
	vec_free(&v);
}

int main(void)
{
	RUN(push_pop_lifo);
	RUN(growth_is_geometric);
	RUN(at_bounds);
	RUN(insert_and_remove_shift);
	RUN(many_inserts_at_front);
	RUN(reserve_rejects_overflow);
	return check_summary();
}
