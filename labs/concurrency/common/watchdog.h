/*
 * watchdog.h — turn a hang into a failed test.
 *
 *   int main(void) { watchdog(30); RUN(...); ... }
 *
 * A concurrency bug often does not crash: a deadlock or a thread that waits forever just
 * stops the program. watchdog(seconds) arms SIGALRM; if the tests are still running when
 * it fires, it prints which test was running and exits with status 2. It also makes stdout
 * line-buffered, so the lines printed before the hang are not lost.
 */
#ifndef WATCHDOG_H
#define WATCHDOG_H

#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "check.h" /* check_current_: the name of the test that is running */

static void watchdog_fire_(int sig)
{
	static const char msg[] = "    FAIL watchdog: the tests did not finish in time "
				  "(a deadlock, or a thread waiting forever?)\n";
	static const char still[] = "    still running: ";
	const char *name = __atomic_load_n(&check_current_, __ATOMIC_RELAXED);
	ssize_t ignored;

	(void)sig;
	/* write(), strlen() and _exit() are async-signal-safe; printf is not. */
	ignored = write(STDOUT_FILENO, msg, sizeof msg - 1);
	if (name) {
		ignored = write(STDOUT_FILENO, still, sizeof still - 1);
		ignored = write(STDOUT_FILENO, name, strlen(name));
		ignored = write(STDOUT_FILENO, "\n", 1);
	}
	(void)ignored;
	_exit(2);
}

static inline void watchdog(unsigned seconds)
{
	setvbuf(stdout, NULL, _IOLBF, 0);
	signal(SIGALRM, watchdog_fire_);
	alarm(seconds);
}

#endif /* WATCHDOG_H */
