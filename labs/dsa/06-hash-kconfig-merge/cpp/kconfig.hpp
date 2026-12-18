// .config line parser and merge step: given in Lab 3.2 (you do not edit these).
#ifndef KCONFIG_HPP
#define KCONFIG_HPP

#include <optional>
#include <ostream>
#include <string>
#include <string_view>

#include "symtab.hpp"

struct ConfigLine {
	std::string_view name, value; // views into the parsed line
};

// Parse one line of a .config or a config fragment.
//   "CONFIG_FOO=y"             -> name "CONFIG_FOO", value "y"
//   "CONFIG_CMDLINE=\"a b\""   -> value "\"a b\"" (kept as written)
//   "# CONFIG_FOO is not set"  -> value "n"
// std::nullopt for a blank line or any other comment.
std::optional<ConfigLine> kconfig_parse_line(std::string_view line);

// Read a config file into t, line by line. When a symbol already in t gets a different
// value, print a message in the style of scripts/kconfig/merge_config.sh to *log (if not
// null). Returns the number of symbol lines read, or -1 if the file cannot be opened.
long kconfig_merge_file(SymTab &t, const std::string &path, std::ostream *log);

// Print t as a .config: "CONFIG_X=v", or "# CONFIG_X is not set" for "n".
void kconfig_write(const SymTab &t, std::ostream &out);

#endif
