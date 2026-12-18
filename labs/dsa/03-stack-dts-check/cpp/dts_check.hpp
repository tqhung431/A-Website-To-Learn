#ifndef DTS_CHECK_HPP
#define DTS_CHECK_HPP

#include <cstddef>
#include <string_view>

// Maximum nesting depth. Fixed: no heap, like code that runs before the heap exists.
inline constexpr std::size_t dts_max_depth = 64;

enum class DtsStatus {
	ok = 0,
	unexpected_close, // a closer with nothing open, e.g. "};" at top level
	mismatch,         // closer does not match the innermost opener: "{ ... >"
	unclosed,         // end of input with an opener still open
	too_deep,         // more than dts_max_depth openers nested
	unterminated,     // end of input inside a "string" or a block comment
};

struct DtsError {
	DtsStatus status = DtsStatus::ok;
	unsigned line = 0, col = 0; // 1-based position of the offending character
	char found = '\0';          // the character at line:col
	char expected = '\0';       // for mismatch / unclosed: the closer that was needed
};

// Check that (), [], {} and <> are balanced in a device tree source text.
// Brackets inside "strings", // line comments and block comments are ignored.
// Every '<' opens and every '>' closes (shifts like "a >> 1" are out of scope).
DtsError dts_check(std::string_view src);

std::string_view dts_status_str(DtsStatus s);

#endif
