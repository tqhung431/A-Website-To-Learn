// Given code for Lab 3.2: parse and merge .config files.
#include <fstream>

#include "kconfig.hpp"

static std::string_view trim(std::string_view s)
{
	while (!s.empty() && (s.front() == ' ' || s.front() == '\t'))
		s.remove_prefix(1);
	while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ' || s.back() == '\t'))
		s.remove_suffix(1);
	return s;
}

// std::string_view::starts_with / ends_with are C++20.
static bool starts_with(std::string_view s, std::string_view p) { return s.substr(0, p.size()) == p; }
static bool ends_with(std::string_view s, std::string_view p)
{
	return s.size() >= p.size() && s.substr(s.size() - p.size()) == p;
}

std::optional<ConfigLine> kconfig_parse_line(std::string_view line)
{
	constexpr std::string_view not_set = " is not set";
	std::string_view s = trim(line);

	if (starts_with(s, "# CONFIG_")) {
		if (s.size() <= 9 + not_set.size() || !ends_with(s, not_set))
			return std::nullopt;
		return ConfigLine{ s.substr(2, s.size() - 2 - not_set.size()), "n" };
	}
	if (!starts_with(s, "CONFIG_"))
		return std::nullopt; // blank line or comment
	auto eq = s.find('=');
	if (eq == std::string_view::npos || eq == 7)
		return std::nullopt;
	return ConfigLine{ s.substr(0, eq), s.substr(eq + 1) };
}

static void print_line(std::ostream &f, std::string_view name, std::string_view value)
{
	if (value == "n")
		f << "# " << name << " is not set\n";
	else
		f << name << '=' << value << '\n';
}

long kconfig_merge_file(SymTab &t, const std::string &path, std::ostream *log)
{
	std::ifstream f(path);
	std::string line, old;
	long count = 0;

	if (!f)
		return -1;
	while (std::getline(f, line)) {
		auto l = kconfig_parse_line(line);

		if (!l)
			continue;
		count++;
		if (const Sym *s = t.find(l->name))
			old = s->value;
		if (t.set(l->name, l->value) == SetResult::replaced && log) {
			*log << "Value of " << l->name << " is redefined by fragment " << path << ":\n";
			*log << "Previous  value: ";
			print_line(*log, l->name, old);
			*log << "New value:       ";
			print_line(*log, l->name, l->value);
			*log << '\n';
		}
	}
	return count;
}

void kconfig_write(const SymTab &t, std::ostream &out)
{
	for (const auto &s : t.all())
		print_line(out, s->name, s->value);
}
