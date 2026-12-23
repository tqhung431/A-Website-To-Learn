/*
 * check.h — a tiny single-header test harness for the concurrency labs (copied from labs/dsa/common).
 *
 *   TEST(name) { CHECK(x == 1); CHECK_EQ(a, b); }
 *   int main(void) { RUN(name); return check_summary(); }
 *
 * A failed check prints file:line and the expression, then the test continues
 * so you see every failure at once. The same header works for the C++ labs (cpp/).
 * The exit code is non-zero if anything failed.
 */
#ifndef CHECK_H
#define CHECK_H

#include <stdio.h>

static int check_failed_;
static int check_total_;
static int tests_failed_;
static int tests_run_;
/* The test running now, for watchdog.h. Atomic builtins: a signal handler on another
 * thread reads it. */
static const char *check_current_;

#define CHECK(cond)                                                              \
	do {                                                                     \
		check_total_++;                                                  \
		if (!(cond)) {                                                   \
			check_failed_++;                                         \
			printf("    FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
		}                                                                \
	} while (0)

/* Compare two integer-like values and print both on failure. */
#define CHECK_EQ(a, b)                                                           \
	do {                                                                     \
		long long check_a_ = (long long)(a), check_b_ = (long long)(b); \
		check_total_++;                                                  \
		if (check_a_ != check_b_) {                                      \
			check_failed_++;                                         \
			printf("    FAIL %s:%d: %s == %s (got %lld, want %lld)\n", \
			       __FILE__, __LINE__, #a, #b, check_a_, check_b_);  \
		}                                                                \
	} while (0)

#define TEST(name) static void name(void)

#ifdef __cplusplus
/*
 * C++ only. CHECK_THROWS(expr, type): expr must throw an exception of that type.
 * RUN() also catches an exception that escapes a test, counts it as a failed check
 * and goes on with the next test.
 */
#include <exception>

#define CHECK_THROWS(expr, type)                                                 \
	do {                                                                     \
		bool check_thrown_ = false;                                      \
		check_total_++;                                                  \
		try {                                                            \
			(void)(expr);                                            \
		} catch (const type &) {                                         \
			check_thrown_ = true;                                    \
		} catch (...) {                                                  \
		}                                                                \
		if (!check_thrown_) {                                            \
			check_failed_++;                                         \
			printf("    FAIL %s:%d: %s does not throw %s\n", __FILE__, \
			       __LINE__, #expr, #type);                          \
		}                                                                \
	} while (0)

static inline void check_call_(void (*fn)(void), const char *name)
{
	try {
		fn();
	} catch (const std::exception &e) {
		check_total_++;
		check_failed_++;
		printf("    FAIL %s: exception escaped the test: %s\n", name, e.what());
	} catch (...) {
		check_total_++;
		check_failed_++;
		printf("    FAIL %s: unknown exception escaped the test\n", name);
	}
}
#define CHECK_CALL_(name) check_call_(name, #name)
#else
#define CHECK_CALL_(name) name()
#endif

#define RUN(name)                                                                \
	do {                                                                     \
		int before_ = check_failed_;                                     \
		tests_run_++;                                                    \
		__atomic_store_n(&check_current_, (const char *)#name, __ATOMIC_RELAXED); \
		CHECK_CALL_(name);                                               \
		if (check_failed_ == before_) {                                  \
			printf("  ok   %s\n", #name);                            \
		} else {                                                         \
			tests_failed_++;                                         \
			printf("  FAIL %s\n", #name);                            \
		}                                                                \
	} while (0)

static inline int check_summary(void)
{
	printf("%d/%d tests passed, %d/%d checks failed\n", tests_run_ - tests_failed_,
	       tests_run_, check_failed_, check_total_);
	return tests_failed_ ? 1 : 0;
}

#endif /* CHECK_H */
