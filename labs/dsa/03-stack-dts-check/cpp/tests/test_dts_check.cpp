#include <string>

#include "check.h"
#include "dts_check.hpp"
#include "fixed_stack.hpp"

using S = DtsStatus;

TEST(fixed_stack_basics)
{
	FixedStack<int, 2> s;

	CHECK(!s.pop() && !s.peek());
	CHECK(s.push(1) && s.push(2));
	CHECK(!s.push(3)); // full
	CHECK(s.peek() == 2 && s.size() == 2);
	CHECK(s.pop() == 2 && s.pop() == 1 && !s.pop());
}

TEST(balanced_sources)
{
	CHECK(dts_check("").status == S::ok);
	CHECK(dts_check("/ { };").status == S::ok);
	CHECK(dts_check("/ { a { reg = <0x0 0x1000>; b = [00 11]; }; };").status == S::ok);
	CHECK(dts_check("x = <(1 + (2 * 3))>;").status == S::ok);
}

TEST(ignores_strings_and_comments)
{
	CHECK(dts_check("/ { s = \"}}}>>]\"; };").status == S::ok);
	CHECK(dts_check("/ { s = \"a \\\" } b\"; };").status == S::ok); // escaped quote
	CHECK(dts_check("/ { // } ] >\n};").status == S::ok);
	CHECK(dts_check("/ { /* } \n ] */ };").status == S::ok);
}

TEST(unexpected_close)
{
	DtsError e = dts_check("/ { };\n};");

	CHECK(e.status == S::unexpected_close);
	CHECK_EQ(e.line, 2);
	CHECK_EQ(e.col, 1);
	CHECK_EQ(e.found, '}');
}

TEST(mismatch_reports_expected_closer)
{
	// the '<' on line 2 is closed by '}' on line 3
	DtsError e = dts_check("/ {\n\treg = <0x0 0x1000;\n};\n");

	CHECK(e.status == S::mismatch);
	CHECK_EQ(e.line, 3);
	CHECK_EQ(e.col, 1);
	CHECK_EQ(e.found, '}');
	CHECK_EQ(e.expected, '>');
}

TEST(unclosed_points_at_innermost_opener)
{
	DtsError e = dts_check("/ {\n\tnode {\n\t\tx = <1>;\n");

	CHECK(e.status == S::unclosed);
	CHECK_EQ(e.line, 2); // "node {": the innermost, not the root "/ {"
	CHECK_EQ(e.col, 7);
	CHECK_EQ(e.found, '{');
	CHECK_EQ(e.expected, '}');
}

TEST(depth_limit)
{
	std::string src = std::string(dts_max_depth, '{') + std::string(dts_max_depth, '}');

	CHECK(dts_check(src).status == S::ok); // exactly the limit is fine

	DtsError e = dts_check(std::string(dts_max_depth + 1, '('));
	CHECK(e.status == S::too_deep);
	CHECK_EQ(e.col, dts_max_depth + 1);
}

TEST(unterminated)
{
	DtsError e = dts_check("/ {\n\ts = \"oops;\n};\n");

	CHECK(e.status == S::unterminated);
	CHECK_EQ(e.line, 2);
	CHECK_EQ(e.col, 6);
	CHECK(dts_check("/ { /* never closed").status == S::unterminated);
}

int main()
{
	RUN(fixed_stack_basics);
	RUN(balanced_sources);
	RUN(ignores_strings_and_comments);
	RUN(unexpected_close);
	RUN(mismatch_reports_expected_closer);
	RUN(unclosed_points_at_innermost_opener);
	RUN(depth_limit);
	RUN(unterminated);
	return check_summary();
}
