/*
 * memmap: check a list of address ranges for overlaps and print the sorted map.
 *
 *   memmap FILE...      each line: NAME BASE SIZE   (numbers in C syntax, e.g. 0xfe201000)
 *
 * Lines starting with '#' are comments. Exit status 1 if any range overlaps another.
 */
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "region.h"

#define MAX_REGIONS 4096

static struct region regions[MAX_REGIONS];
static char names[MAX_REGIONS][64];

int main(int argc, char **argv)
{
	struct bst_root root = BST_ROOT_INIT;
	int n = 0, errors = 0;
	uint64_t prev_end = 0;
	int have_prev = 0;

	if (argc < 2) {
		fprintf(stderr, "usage: %s FILE...\n", argv[0]);
		return 2;
	}
	for (int a = 1; a < argc; a++) {
		FILE *f = fopen(argv[a], "r");
		char line[256];
		int lineno = 0;

		if (!f) {
			fprintf(stderr, "%s: cannot open %s\n", argv[0], argv[a]);
			return 2;
		}
		while (fgets(line, sizeof(line), f) && n < MAX_REGIONS) {
			struct region *r = &regions[n], *clash = NULL;
			char name[64];
			unsigned long long base, size;
			int e;

			lineno++;
			if (line[0] == '#' || line[0] == '\n')
				continue;
			if (sscanf(line, "%63s %lli %lli", name, (long long *)&base, (long long *)&size) != 3) {
				fprintf(stderr, "%s:%d: expected NAME BASE SIZE\n", argv[a], lineno);
				errors++;
				continue;
			}
			strcpy(names[n], name);
			*r = (struct region){ .base = base, .size = size, .name = names[n] };
			e = region_insert(&root, r, &clash);
			if (e == -EEXIST) {
				fprintf(stderr, "%s:%d: %s [0x%" PRIx64 "-0x%" PRIx64 "] overlaps %s [0x%" PRIx64
						"-0x%" PRIx64 "]\n", argv[a], lineno, r->name, r->base, region_last(r),
					clash->name, clash->base, region_last(clash));
				errors++;
			} else if (e) {
				fprintf(stderr, "%s:%d: %s: invalid size\n", argv[a], lineno, name);
				errors++;
			} else {
				n++;
			}
		}
		fclose(f);
	}

	printf("%-12s %-18s %-18s %12s\n", "name", "first", "last", "size");
	for (struct bst_node *p = bst_first(&root); p; p = bst_next(p)) {
		struct region *r = bst_entry(p, struct region, node);

		if (have_prev && r->base > prev_end)
			printf("%-12s %-18s %-18s %#12" PRIx64 "\n", "  (gap)", "", "", r->base - prev_end);
		printf("%-12s 0x%016" PRIx64 " 0x%016" PRIx64 " %#12" PRIx64 "\n", r->name, r->base,
		       region_last(r), r->size);
		prev_end = region_last(r) + 1;
		have_prev = 1;
	}
	printf("%d regions, tree height %zu\n", n, bst_height(&root));
	return errors ? 1 : 0;
}
