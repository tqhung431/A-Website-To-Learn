#include <stdlib.h>

#include "check.h"
#include "search.h"

static const int32_t sorted[] = { -7, -2, 0, 3, 3, 8, 15, 42 };
#define N (sizeof(sorted) / sizeof(sorted[0]))

TEST(linear_finds_every_element)
{
	for (size_t i = 0; i < N; i++)
		CHECK(sorted[linear_search(sorted, N, sorted[i])] == sorted[i]);
	CHECK_EQ(linear_search(sorted, N, 5), -1);
}

TEST(binary_finds_every_element)
{
	for (size_t i = 0; i < N; i++) {
		long r = binary_search(sorted, N, sorted[i]);
		CHECK(r >= 0 && sorted[r] == sorted[i]);
	}
}

TEST(binary_missing_keys)
{
	/* below the first, between elements, above the last */
	CHECK_EQ(binary_search(sorted, N, -100), -1);
	CHECK_EQ(binary_search(sorted, N, 1), -1);
	CHECK_EQ(binary_search(sorted, N, 100), -1);
}

TEST(binary_edge_sizes)
{
	int32_t one = 9;

	CHECK_EQ(binary_search(NULL, 0, 9), -1); /* empty array must not be read */
	CHECK_EQ(binary_search(&one, 1, 9), 0);
	CHECK_EQ(binary_search(&one, 1, 8), -1);
}

TEST(binary_matches_linear_on_random_data)
{
	enum { M = 1000 };
	int32_t *a = malloc(M * sizeof(*a));

	CHECK(a != NULL);
	if (!a)
		return;
	srand(1);
	a[0] = rand() % 10;
	for (size_t i = 1; i < M; i++)
		a[i] = a[i - 1] + 1 + rand() % 5; /* strictly increasing */
	for (int32_t key = -5; key < a[M - 1] + 5; key++) {
		long l = linear_search(a, M, key), b = binary_search(a, M, key);
		if (l != b) {
			CHECK_EQ(b, l);
			break;
		}
	}
	free(a);
}

int main(void)
{
	RUN(linear_finds_every_element);
	RUN(binary_finds_every_element);
	RUN(binary_missing_keys);
	RUN(binary_edge_sizes);
	RUN(binary_matches_linear_on_random_data);
	return check_summary();
}
