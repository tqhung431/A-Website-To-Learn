#include "dts_check.hpp"
#include "fixed_stack.hpp"

namespace {

struct Opener {
	char ch;
	unsigned line, col;
};

char closer_for(char open)
{
	switch (open) {
	case '(': return ')';
	case '[': return ']';
	case '{': return '}';
	case '<': return '>';
	}
	return '\0';
}

} // namespace

DtsError dts_check(std::string_view src)
{
	FixedStack<Opener, dts_max_depth> st;
	unsigned line = 1, col = 0;
	unsigned sline = 0, scol = 0; // where the current string/comment started
	enum { CODE, STRING, LINE_COMMENT, BLOCK_COMMENT } mode = CODE;
	auto at = [&](std::size_t i) { return i < src.size() ? src[i] : '\0'; };

	for (std::size_t i = 0; i < src.size(); i++) {
		char c = src[i];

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
			if (c == '\\' && at(i + 1) && at(i + 1) != '\n') {
				i++; // skip the escaped character
				col++;
			} else if (c == '"') {
				mode = CODE;
			}
			continue;
		case LINE_COMMENT:
			continue;
		case BLOCK_COMMENT:
			if (c == '*' && at(i + 1) == '/') {
				i++;
				col++;
				mode = CODE;
			}
			continue;
		case CODE:
			break;
		}

		if (c == '"') {
			mode = STRING, sline = line, scol = col;
		} else if (c == '/' && at(i + 1) == '/') {
			mode = LINE_COMMENT;
		} else if (c == '/' && at(i + 1) == '*') {
			mode = BLOCK_COMMENT, sline = line, scol = col;
			i++;
			col++;
		} else if (c == '(' || c == '[' || c == '{' || c == '<') {
			if (!st.push({ c, line, col }))
				return { DtsStatus::too_deep, line, col, c, '\0' };
		} else if (c == ')' || c == ']' || c == '}' || c == '>') {
			auto o = st.pop();

			if (!o)
				return { DtsStatus::unexpected_close, line, col, c, '\0' };
			if (closer_for(o->ch) != c)
				return { DtsStatus::mismatch, line, col, c, closer_for(o->ch) };
		}
	}

	if (mode == STRING || mode == BLOCK_COMMENT)
		return { DtsStatus::unterminated, sline, scol, mode == STRING ? '"' : '/', '\0' };

	if (auto o = st.peek()) // the innermost opener: the most useful hint
		return { DtsStatus::unclosed, o->line, o->col, o->ch, closer_for(o->ch) };

	return {};
}

std::string_view dts_status_str(DtsStatus s)
{
	switch (s) {
	case DtsStatus::ok: return "ok";
	case DtsStatus::unexpected_close: return "unexpected closing bracket";
	case DtsStatus::mismatch: return "mismatched bracket";
	case DtsStatus::unclosed: return "unclosed bracket";
	case DtsStatus::too_deep: return "nesting too deep";
	case DtsStatus::unterminated: return "unterminated string or comment";
	}
	return "?";
}
