#include <string.h>

#include "FreeRTOS.h"
#include "task.h"

#include "mps2.h"
#include "report.h"

static char state_letter(eTaskState s)
{
	switch (s) {
	case eRunning:   return 'X';
	case eReady:     return 'R';
	case eBlocked:   return 'B';
	case eSuspended: return 'S';
	case eDeleted:   return 'D';
	default:         return '?';
	}
}

/* Higher priority first; equal priorities by name, so the order never depends on luck. */
static int before(const TaskStatus_t *a, const TaskStatus_t *b)
{
	if (a->uxCurrentPriority != b->uxCurrentPriority)
		return a->uxCurrentPriority > b->uxCurrentPriority;
	return strcmp(a->pcTaskName, b->pcTaskName) < 0;
}

void task_report(void)
{
	static TaskStatus_t st[REPORT_MAX_TASKS]; /* static: 16 x 36 bytes would crowd the stack */
	UBaseType_t n = uxTaskGetSystemState(st, REPORT_MAX_TASKS, NULL);

	/* Insertion sort: n is small, and it is stable. */
	for (UBaseType_t i = 1; i < n; i++) {
		TaskStatus_t t = st[i];
		UBaseType_t j = i;

		while (j > 0 && before(&t, &st[j - 1])) {
			st[j] = st[j - 1];
			j--;
		}
		st[j] = t;
	}

	uart_puts("  task        state  prio  stack\n");
	for (UBaseType_t i = 0; i < n; i++) {
		uart_puts("  ");
		print_padded(st[i].pcTaskName, 12);
		uart_putc(state_letter(st[i].eCurrentState));
		uart_puts("      ");
		uart_putdec(st[i].uxCurrentPriority);
		uart_puts("     ");
		uart_puts(st[i].usStackHighWaterMark < STACK_LOW_WORDS ? "LOW" : "ok");
		uart_puts("\n");
	}
}
