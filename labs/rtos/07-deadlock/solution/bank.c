#include "FreeRTOS.h"
#include "semphr.h"

#include "bank.h"

/* One global order for every lock: the account number. No cycle can form. */
bool transfer(int from, int to, int32_t amount)
{
	int first = from < to ? from : to;
	int second = from < to ? to : from;
	bool ok;

	acct_lock(first);
	acct_lock(second);
	ok = acct[from].balance >= amount;
	if (ok) {
		acct[from].balance -= amount;
		acct[to].balance += amount;
	}
	acct_unlock(second);
	acct_unlock(first);
	return ok;
}

int32_t audit(void)
{
	int32_t sum = 0;

	for (int i = 0; i < N_ACCOUNTS; i++)
		acct_lock(i);
	for (int i = 0; i < N_ACCOUNTS; i++)
		sum += acct[i].balance;
	for (int i = N_ACCOUNTS - 1; i >= 0; i--)
		acct_unlock(i);
	return sum;
}
