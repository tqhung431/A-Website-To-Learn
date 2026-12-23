/*
 * bank.c — Lab 1.1, reference solution: every lock is taken in index order, so no cycle of
 * threads waiting for each other can form.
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
	int rc = BANK_OK;

	if (from == to || from >= b->n || to >= b->n || amount <= 0)
		return BANK_EINVAL;

	size_t lo = from < to ? from : to;
	size_t hi = from < to ? to : from;

	pthread_mutex_lock(&b->acc[lo].lock);
	pthread_mutex_lock(&b->acc[hi].lock);
	if (b->acc[from].balance < amount) {
		rc = BANK_EFUNDS;
	} else {
		b->acc[from].balance -= amount;
		b->acc[to].balance += amount;
	}
	pthread_mutex_unlock(&b->acc[hi].lock);
	pthread_mutex_unlock(&b->acc[lo].lock);
	return rc;
}

int64_t bank_total(struct bank *b)
{
	int64_t sum = 0;

	for (size_t i = 0; i < b->n; i++)
		pthread_mutex_lock(&b->acc[i].lock);
	for (size_t i = 0; i < b->n; i++)
		sum += b->acc[i].balance;
	for (size_t i = b->n; i-- > 0;)
		pthread_mutex_unlock(&b->acc[i].lock);
	return sum;
}
