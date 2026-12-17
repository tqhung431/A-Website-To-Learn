/* bank.h — Lab 3.2: four accounts, one mutex each, several tasks moving money. */
#ifndef BANK_H
#define BANK_H

#include <stdbool.h>
#include <stdint.h>

#include "FreeRTOS.h"
#include "semphr.h"

#define N_ACCOUNTS 4
#define TOTAL      400 /* money in the bank; transfers never change it */

struct account {
	int32_t balance;
	SemaphoreHandle_t lock; /* a mutex: hold it to read or change balance */
};
extern struct account acct[N_ACCOUNTS];

/*
 * Given (main.c). acct_lock() takes the account's mutex (waiting as long as it takes),
 * then spends 1 ms "reading the ledger". It also notes which account the caller is
 * waiting for, so that a deadlock can be reported.
 */
void acct_lock(int i);
void acct_unlock(int i);

/* Yours (bank.c). */
bool transfer(int from, int to, int32_t amount); /* false: not enough money, nothing moved */
int32_t audit(void);                             /* the sum of all balances, all locked at once */

#endif /* BANK_H */
