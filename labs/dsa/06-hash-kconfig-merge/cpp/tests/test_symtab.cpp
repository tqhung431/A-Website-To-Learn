#include <cstdint>
#include <sstream>
#include <string>
#include <vector>

#include "check.h"
#include "kconfig.hpp"
#include "symtab.hpp"

struct Item {
	int v;
	Item *next = nullptr;
	Item **pprev = nullptr;
};

TEST(fnv1a_vectors)
{
	// Published FNV-1a 32-bit test vectors.
	CHECK_EQ(fnv1a(""), 0x811c9dc5u);
	CHECK_EQ(fnv1a("a"), 0xe40c292cu);
	CHECK_EQ(fnv1a("foobar"), 0xbf9cf968u);
	CHECK_EQ(fnv1a("\xff"), 0x7a0b824eu); // byte >= 0x80: must not sign-extend
}

TEST(hlist_add_and_del)
{
	Item *h = nullptr;
	Item a{ 1 }, b{ 2 }, c{ 3 };
	std::vector<int> seen;

	hlist_add_head(a, h);
	hlist_add_head(b, h);
	hlist_add_head(c, h);
	CHECK(h == &c);
	CHECK(c.pprev == &h);
	CHECK(b.pprev == &c.next);
	CHECK(a.pprev == &b.next);
	CHECK(a.next == nullptr);
	for (Item *p = h; p && seen.size() < 4; p = p->next)
		seen.push_back(p->v);
	CHECK(seen == std::vector<int>({ 3, 2, 1 }));
	if (seen.size() != 3)
		return; // the deletes below need a correctly linked list

	hlist_del(b); // middle
	CHECK(c.next == &a);
	CHECK(a.pprev == &c.next);
	CHECK(b.next == nullptr && b.pprev == nullptr);
	hlist_del(c); // first: needs no special case thanks to pprev
	CHECK(h == &a);
	CHECK(a.pprev == &h);
	hlist_del(a); // last one left
	CHECK(h == nullptr);
}

TEST(set_find_replace)
{
	SymTab t;
	std::string name = "CONFIG_VFAT_FS", value = "m";

	CHECK(t.find("CONFIG_VFAT_FS") == nullptr);
	CHECK(t.set(name, value) == SetResult::added);
	name[7] = 'X'; // the table must hold its own copies, not views into these strings
	value[0] = 'X';
	const Sym *s = t.find("CONFIG_VFAT_FS");
	CHECK(s != nullptr);
	if (s)
		CHECK(s->value == "m");
	CHECK(t.set("CONFIG_VFAT_FS", "m") == SetResult::unchanged);
	CHECK(t.set("CONFIG_VFAT_FS", "y") == SetResult::replaced);
	s = t.find("CONFIG_VFAT_FS");
	if (s)
		CHECK(s->value == "y");
	CHECK_EQ(t.count(), 1);
	CHECK(t.find("CONFIG_VFAT") == nullptr); // a prefix is a different key
}

TEST(colliding_names_share_a_bucket)
{
	std::string a, b;
	std::size_t want = 0;
	bool found = false;
	SymTab t;

	// Find two names in the same bucket (birthday paradox: quick).
	for (int i = 0; i < 2000 && !found; i++) {
		a = "CONFIG_A" + std::to_string(i);
		want = fnv1a(a) & (symtab_size - 1);
		for (int j = i + 1; j < 2000 && !found; j++) {
			b = "CONFIG_A" + std::to_string(j);
			found = (fnv1a(b) & (symtab_size - 1)) == want;
		}
	}
	CHECK(found);
	CHECK(t.set(a, "1") == SetResult::added);
	CHECK(t.set(b, "2") == SetResult::added);
	const Sym *sa = t.find(a), *sb = t.find(b);
	CHECK(sa && sb && sa != sb);
	if (sa && sb)
		CHECK(sa->value == "1" && sb->value == "2");
	CHECK(t.bucket_first(want) != nullptr);
}

TEST(ten_thousand_symbols)
{
	SymTab t;
	int missing = 0;

	for (int i = 0; i < 10000; i++)
		if (t.set("CONFIG_SYM_" + std::to_string(i), std::to_string(i)) != SetResult::added)
			missing++;
	CHECK_EQ(missing, 0);
	CHECK_EQ(t.count(), 10000);
	for (int i = 0; i < 10000; i++) {
		const Sym *s = t.find("CONFIG_SYM_" + std::to_string(i));

		if (!s || s->value != std::to_string(i))
			missing++;
	}
	CHECK_EQ(missing, 0);
	auto st = t.stats();
	// About 19.5 per bucket on average; a working hash keeps the worst under 40.
	CHECK(st.longest > 0 && st.longest < 40);
	CHECK_EQ(st.empty, 0);
	t.clear();
	CHECK_EQ(t.count(), 0);
	CHECK(t.find("CONFIG_SYM_1") == nullptr);
}

// Rename a symbol in place, behind the table's back: it stays in the bucket of its OLD
// name. A find() that hashes the name and walks that one bucket cannot see it any more;
// a find() that walks every symbol (all()) still finds it.
TEST(find_looks_in_one_bucket)
{
	std::string name = "CONFIG_SPY_0";
	SymTab t;

	CHECK(t.set(name, "y") == SetResult::added);
	Sym *s = const_cast<Sym *>(t.find(name)); // the table owns a non-const Sym
	CHECK(s != nullptr);
	if (!s)
		return;
	std::size_t home = t.bucket_index(name);
	do
		name.back()++; // CONFIG_SPY_1, _2, ...: until it hashes to another bucket
	while (t.bucket_index(name) == home);
	s->name = name;
	CHECK(t.find(name) == nullptr); // found: find() did not use the hash
}

TEST(first_seen_order_is_kept)
{
	SymTab t;
	std::vector<std::string> names;

	t.set("CONFIG_C", "y");
	t.set("CONFIG_A", "y");
	t.set("CONFIG_B", "y");
	t.set("CONFIG_C", "m"); // a replace must not move it to the end
	for (const auto &s : t.all())
		names.push_back(s->name);
	CHECK(names == std::vector<std::string>({ "CONFIG_C", "CONFIG_A", "CONFIG_B" }));
}

TEST(parse_config_lines)
{
	auto l1 = kconfig_parse_line("CONFIG_VFAT_FS=m\n");
	auto l2 = kconfig_parse_line("# CONFIG_DEBUG_INFO is not set\n");
	auto l5 = kconfig_parse_line("CONFIG_CMDLINE=\"a=b c\"\n");

	CHECK(l1 && l1->name == "CONFIG_VFAT_FS" && l1->value == "m");
	CHECK(l2 && l2->name == "CONFIG_DEBUG_INFO" && l2->value == "n");
	CHECK(!kconfig_parse_line("# Kernel hacking\n"));
	CHECK(!kconfig_parse_line("\n"));
	CHECK(l5 && l5->value == "\"a=b c\""); // only the first '=' splits
}

TEST(merge_sample_fragments)
{
	SymTab t;
	std::ostringstream log;
	std::string line;
	int redefined = 0;

	CHECK_EQ(kconfig_merge_file(t, "../samples/base.config", &log), 10);
	CHECK_EQ(kconfig_merge_file(t, "../samples/frag.cfg", &log), 5);
	CHECK_EQ(t.count(), 11);
	const Sym *s = t.find("CONFIG_VFAT_FS");
	CHECK(s && s->value == "y");
	s = t.find("CONFIG_DEBUG_INFO");
	CHECK(s && s->value == "y");
	s = t.find("CONFIG_USB_SERIAL");
	CHECK(s && s->value == "n");
	CHECK(!t.all().empty() && t.all().back()->name == "CONFIG_DYNAMIC_DEBUG");

	std::istringstream in(log.str());
	while (std::getline(in, line))
		if (line.find("is redefined by fragment") != std::string::npos)
			redefined++;
	CHECK_EQ(redefined, 3); // LOG_BUF_SHIFT is set to the same value: no message
}

int main()
{
	RUN(fnv1a_vectors);
	RUN(hlist_add_and_del);
	RUN(set_find_replace);
	RUN(colliding_names_share_a_bucket);
	RUN(ten_thousand_symbols);
	RUN(find_looks_in_one_bucket);
	RUN(first_seen_order_is_kept);
	RUN(parse_config_lines);
	RUN(merge_sample_fragments);
	return check_summary();
}
