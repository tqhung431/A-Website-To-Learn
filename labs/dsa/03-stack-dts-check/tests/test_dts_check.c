#include <stdio.h>
#include <string.h>

#include "check.h"
#include "dts_check.h"

static struct dts_error run(const char *src)
{
	struct dts_error e;

	memset(&e, 0x55, sizeof(e)); /* garbage, so "forgot to fill err" is visible */
	dts_check(src, &e);
	return e;
}

TEST(balanced_sources)
{
	CHECK_EQ(run("").status, DTS_OK);
	CHECK_EQ(run("/ { };").status, DTS_OK);
	CHECK_EQ(run("/ { a { reg = <0x0 0x1000>; b = [00 11]; }; };").status, DTS_OK);
	CHECK_EQ(run("x = <(1 + (2 * 3))>;").status, DTS_OK);
}

TEST(ignores_strings_and_comments)
{
	CHECK_EQ(run("/ { s = \"}}}>>]\"; };").status, DTS_OK);
	CHECK_EQ(run("/ { s = \"a \\\" } b\"; };").status, DTS_OK); /* escaped quote */
	CHECK_EQ(run("/ { // } ] >\n};").status, DTS_OK);
	CHECK_EQ(run("/ { /* } \n ] */ };").status, DTS_OK);
}

TEST(unexpected_close)
{
	struct dts_error e = run("/ { };\n};");

	CHECK_EQ(e.status, DTS_UNEXPECTED_CLOSE);
	CHECK_EQ(e.line, 2);
	CHECK_EQ(e.col, 1);
	CHECK_EQ(e.found, '}');
}

TEST(mismatch_reports_expected_closer)
{
	/* the '<' on line 2 is closed by '}' on line 3 */
	struct dts_error e = run("/ {\n\treg = <0x0 0x1000;\n};\n");

	CHECK_EQ(e.status, DTS_MISMATCH);
	CHECK_EQ(e.line, 3);
	CHECK_EQ(e.col, 1);
	CHECK_EQ(e.found, '}');
	CHECK_EQ(e.expected, '>');
}

TEST(unclosed_points_at_innermost_opener)
{
	struct dts_error e = run("/ {\n\tnode {\n\t\tx = <1>;\n");

	CHECK_EQ(e.status, DTS_UNCLOSED);
	CHECK_EQ(e.line, 2); /* "node {" — the innermost, not the root "/ {" */
	CHECK_EQ(e.col, 7);
	CHECK_EQ(e.found, '{');
	CHECK_EQ(e.expected, '}');
}

TEST(depth_limit)
{
	char src[DTS_MAX_DEPTH * 2 + 4];
	size_t n = 0;

	for (int i = 0; i < DTS_MAX_DEPTH; i++)
		src[n++] = '{';
	for (int i = 0; i < DTS_MAX_DEPTH; i++)
		src[n++] = '}';
	src[n] = '\0';
	CHECK_EQ(run(src).status, DTS_OK); /* exactly the limit is fine */

	memset(src, '(', DTS_MAX_DEPTH + 1);
	src[DTS_MAX_DEPTH + 1] = '\0';
	struct dts_error e = run(src);
	CHECK_EQ(e.status, DTS_TOO_DEEP);
	CHECK_EQ(e.col, DTS_MAX_DEPTH + 1);
}

TEST(unterminated)
{
	struct dts_error e = run("/ {\n\ts = \"oops;\n};\n");

	CHECK_EQ(e.status, DTS_UNTERMINATED);
	CHECK_EQ(e.line, 2);
	CHECK_EQ(e.col, 6);
	CHECK_EQ(run("/ { /* never closed").status, DTS_UNTERMINATED);
}

int main(void)
{
	RUN(balanced_sources);
	RUN(ignores_strings_and_comments);
	RUN(unexpected_close);
	RUN(mismatch_reports_expected_closer);
	RUN(unclosed_points_at_innermost_opener);
	RUN(depth_limit);
	RUN(unterminated);
	return check_summary();
}
