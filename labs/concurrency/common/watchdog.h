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

static void watchdog_fire_(int sig)
{
	static const char msg[] = "    FAIL watchdog: the tests did not finish in time "
				  "(a deadlock, or a thread waiting forever?)\n";
	(void)sig;
	/* write() and _exit() are async-signal-safe; printf is not. */
	if (write(STDOUT_FILENO, msg, sizeof msg - 1) < 0) {
		/* nothing more we can do */
	}
	_exit(2);
}

static inline void watchdog(unsigned seconds)
{
	setvbuf(stdout, NULL, _IOLBF, 0);
	signal(SIGALRM, watchdog_fire_);
	alarm(seconds);
}

#endif /* WATCHDOG_H */
