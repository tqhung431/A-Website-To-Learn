/* report.h — Lab 1.2: a task table, like `top` for FreeRTOS. */
#ifndef REPORT_H
#define REPORT_H

#define REPORT_MAX_TASKS 16
#define STACK_LOW_WORDS  32 /* fewer free words than this at the worst point: "LOW" */

/* Yours (report.c): print one table of every task, see the lab page for the format. */
void task_report(void);

/* Given (main.c). */
void print_padded(const char *s, int width); /* s, then spaces up to width */

#endif /* REPORT_H */
