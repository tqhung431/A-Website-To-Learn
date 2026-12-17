/*
 * 0/1 knapsack: pick firmware features that fit in a flash budget and maximise the
 * total "value" (how much the product needs them). Each feature is in or out.
 */
#ifndef KNAPSACK_H
#define KNAPSACK_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

struct feature {
	char name[32];
	uint32_t kib;   /* flash cost */
	uint32_t value; /* benefit */
};

/* Bytes the caller must provide for the `keep` bit matrix: n rows of budget + 1 bits. */
static inline size_t knapsack_keep_bytes(size_t n, uint32_t budget)
{
	return n * (((size_t)budget + 1 + 7) / 8);
}

/*
 * Lab 7.1 (knapsack.c). Best total value of a subset with total kib <= budget.
 * dp:     caller's array of budget + 1 entries (scratch).
 * keep:   caller's knapsack_keep_bytes(n, budget) bytes (scratch, for reconstruction).
 * chosen: n flags, set to the chosen subset.
 * O(n * budget) time, O(budget) + n * budget bits of memory. No allocation.
 */
uint32_t knapsack(const struct feature *f, size_t n, uint32_t budget, uint32_t *dp,
		  uint8_t *keep, bool *chosen);

#endif
