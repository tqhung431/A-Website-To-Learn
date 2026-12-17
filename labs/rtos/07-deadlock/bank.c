#include "FreeRTOS.h"
#include "semphr.h"

#include "bank.h"

/*
 * TODO (Lab 3.2, step 2). This version works for one teller, and deadlocks with two:
 * one teller moves 0 -> 1 while the other moves 1 -> 0. Make every caller take the
 * two locks in the same order (the lower account number first). Give them back in the
 * opposite order.
 */
bool transfer(int from, int to, int32_t amount)
{
	bool ok;

	acct_lock(from);
	acct_lock(to);
	ok = acct[from].balance >= amount;
	if (ok) {
		acct[from].balance -= amount;
		acct[to].balance += amount;
	}
	acct_unlock(to);
	acct_unlock(from);
	return ok;
}

/*
 * TODO (Lab 3.2, step 3). Lock every account (in the same order as transfer), add up
 * the balances, then unlock them all. Holding all the locks at once is what makes the
 * sum a real snapshot: no transfer can be half done.
 */
int32_t audit(void)
{
	return 0;
}
