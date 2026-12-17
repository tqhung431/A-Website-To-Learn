#include <stdbool.h>

#include "dts_check.h"

/* ---- A fixed-capacity stack of open brackets (TODO: implement) ---- */

struct opener {
	char ch;
	unsigned line, col;
};

struct stack {
	struct opener items[DTS_MAX_DEPTH];
	unsigned top; /* number of items; items[top - 1] is the innermost */
};

static bool stack_push(struct stack *s, struct opener o)
{
	/* TODO (Lab 2.1): return false when full, otherwise store o and grow top. */
	(void)s;
	(void)o;
	return false;
}

static bool stack_pop(struct stack *s, struct opener *out)
{
	/* TODO (Lab 2.1): return false when empty. */
	(void)s;
	(void)out;
	return false;
}

static char closer_for(char open)
{
	switch (open) {
	case '(': return ')';
	case '[': return ']';
	case '{': return '}';
	case '<': return '>';
	}
	return '\0';
}

static enum dts_status fail(struct dts_error *err, enum dts_status st, unsigned line,
			    unsigned col, char found, char expected)
{
	*err = (struct dts_error){ st, line, col, found, expected };
	return st;
}

enum dts_status dts_check(const char *src, struct dts_error *err)
{
	struct stack st = { .top = 0 };
	unsigned line = 1, col = 0;
	unsigned sline = 0, scol = 0; /* where the current string/comment started */
	enum { CODE, STRING, LINE_COMMENT, BLOCK_COMMENT } mode = CODE;

	for (const char *p = src; *p; p++) {
		char c = *p;

		if (c == '\n') {
			line++;
			col = 0;
			if (mode == LINE_COMMENT)
				mode = CODE;
			continue;
		}
		col++;

		switch (mode) {
		case STRING:
			if (c == '\\' && p[1] && p[1] != '\n') {
				p++; /* skip the escaped character */
				col++;
			} else if (c == '"') {
				mode = CODE;
			}
			continue;
		case LINE_COMMENT:
			continue;
		case BLOCK_COMMENT:
			if (c == '*' && p[1] == '/') {
				p++;
				col++;
				mode = CODE;
			}
			continue;
		case CODE:
			break;
		}

		if (c == '"') {
			mode = STRING, sline = line, scol = col;
		} else if (c == '/' && p[1] == '/') {
			mode = LINE_COMMENT;
		} else if (c == '/' && p[1] == '*') {
			mode = BLOCK_COMMENT, sline = line, scol = col;
			p++;
			col++;
		} else if (c == '(' || c == '[' || c == '{' || c == '<') {
			/* TODO (Lab 2.1): push; report DTS_TOO_DEEP if the stack is full. */
			(void)stack_push;
		} else if (c == ')' || c == ']' || c == '}' || c == '>') {
			/* TODO (Lab 2.1): pop; report DTS_UNEXPECTED_CLOSE or DTS_MISMATCH. */
			(void)stack_pop;
		}
	}

	if (mode == STRING || mode == BLOCK_COMMENT)
		return fail(err, DTS_UNTERMINATED, sline, scol, mode == STRING ? '"' : '/', '\0');

	/* TODO (Lab 2.1): if an opener is left, report DTS_UNCLOSED at the INNERMOST opener. */
	(void)closer_for;
	(void)st;

	return fail(err, DTS_OK, 0, 0, '\0', '\0');
}

const char *dts_status_str(enum dts_status s)
{
	static const char *const names[] = {
		[DTS_OK] = "ok",
		[DTS_UNEXPECTED_CLOSE] = "unexpected closing bracket",
		[DTS_MISMATCH] = "mismatched bracket",
		[DTS_UNCLOSED] = "unclosed bracket",
		[DTS_TOO_DEEP] = "nesting too deep",
		[DTS_UNTERMINATED] = "unterminated string or comment",
	};
	return (unsigned)s < sizeof(names) / sizeof(names[0]) ? names[s] : "?";
}
