#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "check.h"
#include "knapsack.h"

#define MAXN 32

static struct feature f[MAXN];
static bool chosen[MAXN];

/* Run knapsack with exactly-sized heap buffers, so ASan sees any overrun. */
static uint32_t run(size_t n, uint32_t budget)
{
	uint32_t *dp = malloc(((size_t)budget + 1) * sizeof(*dp));
	uint8_t *keep = malloc(knapsack_keep_bytes(n, budget) + 1); /* +1: n may be 0 */
	uint32_t v = knapsack(f, n, budget, dp, keep, chosen);

	free(dp);
	free(keep);
	return v;
}

static void set(size_t i, uint32_t kib, uint32_t value)
{
	snprintf(f[i].name, sizeof(f[i].name), "f%zu", i);
	f[i].kib = kib;
	f[i].value = value;
}

/* Is chosen[] a subset that fits and is worth exactly `value`? */
static int consistent(size_t n, uint32_t budget, uint32_t value)
{
	uint64_t kib = 0, v = 0;

	for (size_t i = 0; i < n; i++)
		if (chosen[i]) {
			kib += f[i].kib;
			v += f[i].value;
		}
	return kib <= budget && v == value;
}

TEST(textbook_example)
{
	set(0, 10, 60);
	set(1, 20, 100);
	set(2, 30, 120);
	CHECK_EQ(run(3, 50), 220); /* items 1 and 2, not the best ratio item 0 */
	CHECK(!chosen[0] && chosen[1] && chosen[2]);
	CHECK(consistent(3, 50, 220));
}

TEST(each_feature_at_most_once)
{
	set(0, 10, 10);
	CHECK_EQ(run(1, 100), 10); /* an upward loop would take it 10 times */
	CHECK(chosen[0]);
}

TEST(edge_cases)
{
	set(0, 200, 99);
	CHECK_EQ(run(1, 100), 0); /* does not fit */
	CHECK(!chosen[0]);
	CHECK_EQ(run(0, 100), 0); /* no features */
	set(0, 0, 7);             /* costs nothing: always worth taking */
	set(1, 5, 3);
	CHECK_EQ(run(2, 0), 7);
	CHECK(chosen[0] && !chosen[1]);
	CHECK_EQ(run(2, 5), 10);
	CHECK(chosen[0] && chosen[1]);
}

static uint32_t brute(size_t n, uint32_t budget)
{
	uint32_t best = 0;

	for (uint32_t mask = 0; mask < (1u << n); mask++) {
		uint64_t kib = 0, v = 0;

		for (size_t i = 0; i < n; i++)
			if (mask & (1u << i)) {
				kib += f[i].kib;
				v += f[i].value;
			}
		if (kib <= budget && v > best)
			best = (uint32_t)v;
	}
	return best;
}

TEST(matches_brute_force)
{
	int bad = 0;

	srand(41);
	for (int round = 0; round < 300; round++) {
		size_t n = (size_t)(rand() % 15) + 1;
		uint32_t budget = (uint32_t)(rand() % 300), v;

		for (size_t i = 0; i < n; i++)
			set(i, (uint32_t)(rand() % 120), (uint32_t)(rand() % 100));
		v = run(n, budget);
		if (v != brute(n, budget) || !consistent(n, budget, v))
			bad++;
	}
	CHECK_EQ(bad, 0);
}

TEST(sample_features)
{
	FILE *in = fopen("samples/features.txt", "r");
	char line[256];
	size_t n = 0;
	uint32_t v;

	CHECK(in != NULL);
	if (!in)
		return;
	while (n < MAXN && fgets(line, sizeof(line), in))
		if (line[0] != '#' && sscanf(line, "%31s %u %u", f[n].name, &f[n].kib, &f[n].value) == 3)
			n++;
	fclose(in);
	CHECK_EQ(n, 13);
	v = run(n, 1024);
	CHECK_EQ(v, 565);
	CHECK(consistent(n, 1024, v));
}

int main(void)
{
	RUN(textbook_example);
	RUN(each_feature_at_most_once);
	RUN(edge_cases);
	RUN(matches_brute_force);
	RUN(sample_features);
	return check_summary();
}
