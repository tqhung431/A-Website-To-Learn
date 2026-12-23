/*
 * bank.c — Lab 1.1. bank_transfer and bank_total below work in one thread but take no
 * locks, so concurrent transfers race. Fix both (see the TODOs).
 */
#include <stdlib.h>

#include "bank.h"

int bank_init(struct bank *b, size_t n, int64_t initial)
{
	b->acc = calloc(n, sizeof b->acc[0]);
	if (!b->acc)
		return -1;
	b->n = n;
	for (size_t i = 0; i < n; i++) {
		pthread_mutex_init(&b->acc[i].lock, NULL);
		b->acc[i].balance = initial;
	}
	return 0;
}

void bank_destroy(struct bank *b)
{
	for (size_t i = 0; i < b->n; i++)
		pthread_mutex_destroy(&b->acc[i].lock);
	free(b->acc);
	b->acc = NULL;
	b->n = 0;
}

int64_t bank_balance(struct bank *b, size_t i)
{
	pthread_mutex_lock(&b->acc[i].lock);
	int64_t v = b->acc[i].balance;
	pthread_mutex_unlock(&b->acc[i].lock);
	return v;
}


int bank_transfer(struct bank *b, size_t from, size_t to, int64_t amount)
{
	if (from == to || from >= b->n || to >= b->n || amount <= 0)
		return BANK_EINVAL;

	/*
	 * TODO: hold BOTH account locks from the funds check to the last write, so no other
	 * transfer can slip in between. Lock them in a fixed global order (the lower index
	 * first), not "from, then to": two transfers in opposite directions would otherwise
	 * each hold one lock and wait forever for the other. Unlock both on every return path.
	 */
	if (b->acc[from].balance < amount)
		return BANK_EFUNDS;
	b->acc[from].balance -= amount;
	b->acc[to].balance += amount;
	return BANK_OK;
}

int64_t bank_total(struct bank *b)
{
	int64_t sum = 0;

	/*
	 * TODO: lock EVERY account (in index order, the same global order), add the balances,
	 * then unlock them all. Locking one account at a time is not enough: a transfer could
	 * move money from an account you have not counted yet to one you already counted.
	 */
	for (size_t i = 0; i < b->n; i++)
		sum += b->acc[i].balance;
	return sum;
}
