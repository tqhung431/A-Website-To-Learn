#ifndef DTS_CHECK_H
#define DTS_CHECK_H

#include <stddef.h>

/* Maximum nesting depth. Fixed: no malloc, like code that runs before the heap exists. */
#define DTS_MAX_DEPTH 64

enum dts_status {
	DTS_OK = 0,
	DTS_UNEXPECTED_CLOSE, /* a closer with nothing open, e.g. "};" at top level */
	DTS_MISMATCH,         /* closer does not match the innermost opener: "{ ... >" */
	DTS_UNCLOSED,         /* end of input with an opener still open */
	DTS_TOO_DEEP,         /* more than DTS_MAX_DEPTH openers nested */
	DTS_UNTERMINATED,     /* end of input inside a "string" or a block comment */
};

struct dts_error {
	enum dts_status status;
	unsigned line, col; /* 1-based position of the offending character */
	char found;         /* the character at line:col */
	char expected;      /* for DTS_MISMATCH / DTS_UNCLOSED: the closer that was needed */
};

/*
 * Check that (), [], {} and <> are balanced in a device tree source text.
 * Brackets inside "strings", // line comments and block comments are ignored.
 * A '>' or '<' that is not part of a cell list (e.g. in "a >> 1" inside an expression)
 * is out of scope for this lab: every '<' opens and every '>' closes.
 * Returns err->status. err must not be NULL.
 */
enum dts_status dts_check(const char *src, struct dts_error *err);

const char *dts_status_str(enum dts_status s);

#endif
