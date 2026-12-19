#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "check.h"
#include "kconfig.h"
#include "symtab.h"

static struct symtab t; /* bucket array is 4 KiB: keep it off the stack */

struct item {
	int v;
	struct hlist_node node;
};

TEST(fnv1a_vectors)
{
	/* Published FNV-1a 32-bit test vectors. */
	CHECK_EQ(fnv1a(""), 0x811c9dc5u);
	CHECK_EQ(fnv1a("a"), 0xe40c292cu);
	CHECK_EQ(fnv1a("foobar"), 0xbf9cf968u);
	CHECK_EQ(fnv1a("\xff"), 0x7a0b824eu); /* byte >= 0x80: must not sign-extend */
}

TEST(hlist_add_and_del)
{
	struct hlist_head h = { NULL };
	struct item a = { 1, { NULL, NULL } }, b = { 2, { NULL, NULL } }, c = { 3, { NULL, NULL } };
	struct item *pos;
	int seen[3], n = 0;

	hlist_add_head(&a.node, &h);
	hlist_add_head(&b.node, &h);
	hlist_add_head(&c.node, &h);
	CHECK(h.first == &c.node);
	CHECK(c.node.pprev == &h.first);
	CHECK(b.node.pprev == &c.node.next);
	CHECK(a.node.pprev == &b.node.next);
	CHECK(a.node.next == NULL);
	hlist_for_each_entry(pos, &h, node)
		if (n < 3)
			seen[n++] = pos->v;
	CHECK_EQ(n, 3);
	if (n != 3)
		return; /* the deletes below need a correctly linked list */
	CHECK(seen[0] == 3 && seen[1] == 2 && seen[2] == 1);

	hlist_del(&b.node); /* middle */
	CHECK(c.node.next == &a.node);
	CHECK(a.node.pprev == &c.node.next);
	CHECK(b.node.next == NULL && b.node.pprev == NULL);
	hlist_del(&c.node); /* first: needs no special case thanks to pprev */
	CHECK(h.first == &a.node);
	CHECK(a.node.pprev == &h.first);
	hlist_del(&a.node); /* last one left */
	CHECK(hlist_empty(&h));
}

TEST(set_find_replace)
{
	char name[] = "CONFIG_VFAT_FS", value[] = "m";
	struct sym *s;

	symtab_init(&t);
	CHECK(symtab_find(&t, "CONFIG_VFAT_FS") == NULL);
	CHECK_EQ(symtab_set(&t, name, value), 0);
	name[7] = 'X'; /* the table must hold its own copies */
	value[0] = 'X';
	s = symtab_find(&t, "CONFIG_VFAT_FS");
	CHECK(s != NULL);
	if (s)
		CHECK(strcmp(s->value, "m") == 0);
	CHECK_EQ(symtab_set(&t, "CONFIG_VFAT_FS", "m"), 2);
	CHECK_EQ(symtab_set(&t, "CONFIG_VFAT_FS", "y"), 1);
	s = symtab_find(&t, "CONFIG_VFAT_FS");
	if (s)
		CHECK(strcmp(s->value, "y") == 0);
	CHECK_EQ(t.count, 1);
	CHECK(symtab_find(&t, "CONFIG_VFAT") == NULL); /* a prefix is a different key */
	symtab_free(&t);
}

TEST(colliding_names_share_a_bucket)
{
	char a[32], b[32];
	unsigned want = 0;
	int found = 0;

	/* Find two names in the same bucket (birthday paradox: quick). */
	for (int i = 0; i < 2000 && !found; i++) {
		snprintf(a, sizeof(a), "CONFIG_A%d", i);
		want = fnv1a(a) & (SYMTAB_SIZE - 1);
		for (int j = i + 1; j < 2000; j++) {
			snprintf(b, sizeof(b), "CONFIG_A%d", j);
			if ((fnv1a(b) & (SYMTAB_SIZE - 1)) == want) {
				found = 1;
				break;
			}
		}
	}
	CHECK(found);
	symtab_init(&t);
	CHECK_EQ(symtab_set(&t, a, "1"), 0);
	CHECK_EQ(symtab_set(&t, b, "2"), 0);
	struct sym *sa = symtab_find(&t, a), *sb = symtab_find(&t, b);
	CHECK(sa && sb && sa != sb);
	if (sa && sb) {
		CHECK(strcmp(sa->value, "1") == 0);
		CHECK(strcmp(sb->value, "2") == 0);
	}
	CHECK(t.buckets[want].first != NULL);
	symtab_free(&t);
}

TEST(ten_thousand_symbols)
{
	char name[32], value[16];
	size_t longest = 0, empty = 0;
	int missing = 0;

	symtab_init(&t);
	for (int i = 0; i < 10000; i++) {
		snprintf(name, sizeof(name), "CONFIG_SYM_%d", i);
		snprintf(value, sizeof(value), "%d", i);
		if (symtab_set(&t, name, value) != 0)
			missing++;
	}
	CHECK_EQ(missing, 0);
	CHECK_EQ(t.count, 10000);
	for (int i = 0; i < 10000; i++) {
		struct sym *s;

		snprintf(name, sizeof(name), "CONFIG_SYM_%d", i);
		snprintf(value, sizeof(value), "%d", i);
		s = symtab_find(&t, name);
		if (!s || strcmp(s->value, value) != 0)
			missing++;
	}
	CHECK_EQ(missing, 0);
	symtab_stats(&t, &longest, &empty);
	/* About 19.5 per bucket on average; a working hash keeps the worst under 40. */
	CHECK(longest > 0 && longest < 40);
	CHECK_EQ(empty, 0);
	symtab_free(&t); /* ASan's leak check fails the run if anything is left */
	CHECK_EQ(t.count, 0);
	CHECK(symtab_find(&t, "CONFIG_SYM_1") == NULL);
}

/*
 * Rename a symbol in place, behind the table's back: it stays in the bucket of its OLD
 * name. A find() that hashes the name and walks that one bucket cannot see it any more;
 * a find() that walks every symbol (the `all` list) still finds it.
 */
TEST(find_looks_in_one_bucket)
{
	char name[] = "CONFIG_SPY_0";
	size_t last = sizeof(name) - 2, home;
	struct sym *s;

	symtab_init(&t);
	CHECK_EQ(symtab_set(&t, name, "y"), 0);
	s = symtab_find(&t, name);
	CHECK(s != NULL);
	if (!s)
		return;
	home = fnv1a(name) & (SYMTAB_SIZE - 1);
	do
		name[last]++; /* CONFIG_SPY_1, _2, ...: until it hashes to another bucket */
	while ((fnv1a(name) & (SYMTAB_SIZE - 1)) == home);
	s->name[last] = name[last];
	CHECK(symtab_find(&t, name) == NULL); /* found: find() did not use the hash */
	symtab_free(&t);
}

TEST(first_seen_order_is_kept)
{
	const char *want[] = { "CONFIG_C", "CONFIG_A", "CONFIG_B" };
	struct sym *s;
	int i = 0, ok = 1;

	symtab_init(&t);
	symtab_set(&t, "CONFIG_C", "y");
	symtab_set(&t, "CONFIG_A", "y");
	symtab_set(&t, "CONFIG_B", "y");
	symtab_set(&t, "CONFIG_C", "m"); /* a replace must not move it to the end */
	list_for_each_entry(s, &t.all, order) {
		if (i >= 3 || strcmp(s->name, want[i]) != 0)
			ok = 0;
		i++;
	}
	CHECK_EQ(i, 3);
	CHECK(ok);
	symtab_free(&t);
}

TEST(parse_config_lines)
{
	char l1[] = "CONFIG_VFAT_FS=m\n", l2[] = "# CONFIG_DEBUG_INFO is not set\n";
	char l3[] = "# Kernel hacking\n", l4[] = "\n", l5[] = "CONFIG_CMDLINE=\"a=b c\"\n";
	char *n, *v;

	CHECK_EQ(kconfig_parse_line(l1, &n, &v), 1);
	CHECK(strcmp(n, "CONFIG_VFAT_FS") == 0 && strcmp(v, "m") == 0);
	CHECK_EQ(kconfig_parse_line(l2, &n, &v), 1);
	CHECK(strcmp(n, "CONFIG_DEBUG_INFO") == 0 && strcmp(v, "n") == 0);
	CHECK_EQ(kconfig_parse_line(l3, &n, &v), 0);
	CHECK_EQ(kconfig_parse_line(l4, &n, &v), 0);
	CHECK_EQ(kconfig_parse_line(l5, &n, &v), 1);
	CHECK(strcmp(v, "\"a=b c\"") == 0); /* only the first '=' splits */
}

TEST(merge_sample_fragments)
{
	FILE *log = tmpfile();
	char buf[256];
	int redefined = 0;
	struct sym *s, *last = NULL;

	CHECK(log != NULL);
	if (!log)
		return;
	symtab_init(&t);
	CHECK_EQ(kconfig_merge_file(&t, "samples/base.config", log), 10);
	CHECK_EQ(kconfig_merge_file(&t, "samples/frag.cfg", log), 5);
	CHECK_EQ(t.count, 11);
	s = symtab_find(&t, "CONFIG_VFAT_FS");
	CHECK(s && strcmp(s->value, "y") == 0);
	s = symtab_find(&t, "CONFIG_DEBUG_INFO");
	CHECK(s && strcmp(s->value, "y") == 0);
	s = symtab_find(&t, "CONFIG_USB_SERIAL");
	CHECK(s && strcmp(s->value, "n") == 0);
	list_for_each_entry(s, &t.all, order)
		last = s;
	CHECK(last && strcmp(last->name, "CONFIG_DYNAMIC_DEBUG") == 0);

	rewind(log);
	while (fgets(buf, sizeof(buf), log))
		if (strstr(buf, "is redefined by fragment"))
			redefined++;
	CHECK_EQ(redefined, 3); /* LOG_BUF_SHIFT is set to the same value: no message */
	fclose(log);
	symtab_free(&t);
}

int main(void)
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
