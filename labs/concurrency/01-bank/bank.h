/*
 * bank.h — Lab 1.1: accounts that many threads move money between.
 *
 * Each account has its own mutex, so two transfers between different accounts run at the
 * same time. The invariant: money is only moved, never created or lost, so the total of
 * all balances never changes. You write bank_transfer and bank_total in bank.c.
 */
#ifndef BANK_H
#define BANK_H

#include <pthread.h>
#include <stddef.h>
#include <stdint.h>

#define BANK_OK 0
#define BANK_EINVAL (-1) /* from == to, an index out of range, or amount <= 0 */
#define BANK_EFUNDS (-2) /* `from` has less than `amount`: nothing changes */

struct account {
	pthread_mutex_t lock; /* protects balance */
	int64_t balance;
};

struct bank {
	size_t n;
	struct account *acc;
};

/* Given. n accounts holding `initial` each. 0, or -1 if out of memory. */
int bank_init(struct bank *b, size_t n, int64_t initial);
void bank_destroy(struct bank *b);
/* Given. One balance, read under its lock. */
int64_t bank_balance(struct bank *b, size_t i);

/* Move `amount` from account `from` to account `to`, all or nothing. */
int bank_transfer(struct bank *b, size_t from, size_t to, int64_t amount);

/* The sum of all balances as one consistent snapshot: never mid-way through a transfer. */
int64_t bank_total(struct bank *b);

#endif /* BANK_H */
