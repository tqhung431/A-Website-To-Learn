/*
 * stats.c — average and worst probe count for two key patterns and two hashes,
 * at 50% and 75% load in a 1024-slot table.
 */
#include <stdio.h>
#include <stdlib.h>

#include "hmap.h"

static struct hmap_slot storage[1024];

static void run(const char *name, hmap_hash_fn h, const char *pattern, uint32_t (*key)(uint32_t), uint32_t n)
{
	struct hmap m;
	uint32_t total = 0, worst = 0;

	hmap_init(&m, storage, 1024, h);
	for (uint32_t i = 0; i < n; i++)
		if (hmap_put(&m, key(i), i) != 0) {
			printf("%-9s %-14s %4u  put failed at i=%u\n", name, pattern, n, i);
			return;
		}
	for (uint32_t i = 0; i < n; i++) {
		uint32_t p = hmap_probes(&m, key(i));

		total += p;
		if (p > worst)
			worst = p;
	}
	printf("%-9s %-14s %4u  avg %6.2f  worst %4u\n", name, pattern, n, (double)total / n, worst);
}

static uint32_t sequential(uint32_t i) { return 0x100 + i; }       /* CAN IDs 0x100, 0x101, ... */
static uint32_t aligned(uint32_t i) { return 0x40000000u + i * 64; } /* 64-byte aligned addresses */
static uint32_t random_key(uint32_t i) { srand(i * 2654435761u + 1); return ((uint32_t)rand() << 16) ^ (uint32_t)rand(); }

int main(void)
{
	printf("%-9s %-14s %4s  %s\n", "hash", "keys", "n", "probes per successful lookup");
	for (uint32_t n = 512; n <= 768; n += 256) {
		run("identity", hash_identity, "sequential", sequential, n);
		run("golden", hash_golden, "sequential", sequential, n);
		run("identity", hash_identity, "aligned x64", aligned, n);
		run("golden", hash_golden, "aligned x64", aligned, n);
		run("identity", hash_identity, "random", random_key, n);
		run("golden", hash_golden, "random", random_key, n);
	}
	return 0;
}
