/*
 * kcfgmerge: merge a base .config with fragments, like
 * scripts/kconfig/merge_config.sh does before it runs `make olddefconfig`.
 *
 *   kcfgmerge [--stats] base.config frag1.cfg [frag2.cfg ...] > merged.config
 *
 * Messages about redefined symbols go to stderr; the merged config goes to stdout.
 * Note: unlike the real script, this does NOT resolve Kconfig dependencies.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "kconfig.h"

static struct symtab t; /* 4 KiB of bucket heads: static, not on the stack */

int main(int argc, char **argv)
{
	int stats = 0, i = 1;

	if (argc > 1 && strcmp(argv[1], "--stats") == 0) {
		stats = 1;
		i++;
	}
	if (i >= argc) {
		fprintf(stderr, "usage: %s [--stats] base.config [fragment ...]\n", argv[0]);
		return 2;
	}
	symtab_init(&t);
	for (; i < argc; i++) {
		long n = kconfig_merge_file(&t, argv[i], stderr);

		if (n < 0) {
			fprintf(stderr, "%s: cannot read %s\n", argv[0], argv[i]);
			symtab_free(&t);
			return 1;
		}
	}
	kconfig_write(&t, stdout);
	if (stats) {
		size_t longest, empty;

		symtab_stats(&t, &longest, &empty);
		fprintf(stderr, "symbols %zu, buckets %u, load %.2f, empty %zu, longest chain %zu\n",
			t.count, SYMTAB_SIZE, (double)t.count / SYMTAB_SIZE, empty, longest);
	}
	symtab_free(&t);
	return 0;
}
