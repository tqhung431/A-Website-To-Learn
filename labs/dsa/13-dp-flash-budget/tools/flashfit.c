/*
 * flashfit: choose features for a flash budget, optimally (DP) and greedily.
 *   flashfit BUDGET_KIB FILE      lines: NAME KIB VALUE
 */
#include <stdio.h>
#include <stdlib.h>

#include "knapsack.h"

#define MAXF 64

static struct feature f[MAXF];
static bool chosen[MAXF], greedy[MAXF];

static int by_ratio(const void *a, const void *b) /* value per KiB, best first */
{
	const struct feature *x = *(const struct feature *const *)a, *y = *(const struct feature *const *)b;
	unsigned long long l = (unsigned long long)x->value * y->kib, r = (unsigned long long)y->value * x->kib;

	return (l < r) - (l > r);
}

static void print(const char *title, const bool *pick, size_t n)
{
	uint32_t kib = 0, value = 0;

	printf("%s:\n", title);
	for (size_t i = 0; i < n; i++)
		if (pick[i]) {
			printf("  %-20s %5u KiB  %3u\n", f[i].name, f[i].kib, f[i].value);
			kib += f[i].kib;
			value += f[i].value;
		}
	printf("  %-20s %5u KiB  %3u\n\n", "total", kib, value);
}

int main(int argc, char **argv)
{
	char line[256];
	size_t n = 0;
	uint32_t budget, used = 0;
	const struct feature *order[MAXF];
	FILE *in;
	uint32_t *dp;
	uint8_t *keep;

	if (argc != 3 || !(in = fopen(argv[2], "r"))) {
		fprintf(stderr, "usage: %s BUDGET_KIB FILE\n", argv[0]);
		return 2;
	}
	budget = (uint32_t)strtoul(argv[1], NULL, 0);
	while (n < MAXF && fgets(line, sizeof(line), in))
		if (line[0] != '#' && sscanf(line, "%31s %u %u", f[n].name, &f[n].kib, &f[n].value) == 3)
			n++;
	fclose(in);

	dp = malloc(((size_t)budget + 1) * sizeof(*dp));
	keep = malloc(knapsack_keep_bytes(n, budget));
	if (!dp || !keep)
		return 2;
	knapsack(f, n, budget, dp, keep, chosen);
	printf("budget %u KiB, %zu features, DP table %zu bytes\n\n", budget, n,
	       ((size_t)budget + 1) * sizeof(*dp) + knapsack_keep_bytes(n, budget));
	print("optimal (dynamic programming)", chosen, n);

	/* Greedy: best value per KiB first, take it if it still fits. */
	for (size_t i = 0; i < n; i++)
		order[i] = &f[i];
	qsort(order, n, sizeof(order[0]), by_ratio);
	for (size_t i = 0; i < n; i++)
		if (used + order[i]->kib <= budget) {
			greedy[order[i] - f] = true;
			used += order[i]->kib;
		}
	print("greedy (value per KiB)", greedy, n);
	free(dp);
	free(keep);
	return 0;
}
