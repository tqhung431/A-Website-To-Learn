/*
 * addr2sym: replace every 0x... address in a log with function+offset/size.
 *   addr2sym System.map < oops.txt
 */
#include <ctype.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "symbols.h"

int main(int argc, char **argv)
{
	struct symtab t;
	char line[1024];
	FILE *f;

	if (argc != 2 || !(f = fopen(argv[1], "r"))) {
		fprintf(stderr, "usage: %s SYSTEM.MAP < log\n", argv[0]);
		return 2;
	}
	if (symtab_load(&t, f) < 0)
		return 2;
	fclose(f);
	qsort(t.s, t.n, sizeof(t.s[0]), sym_cmp); /* nm output is sorted by NAME */

	while (fgets(line, sizeof(line), stdin)) {
		for (char *p = line; *p;) {
			char *end;
			uint64_t a, off, size;
			const struct sym *s;

			if (p[0] != '0' || p[1] != 'x' || !isxdigit((unsigned char)p[2])) {
				putchar(*p++);
				continue;
			}
			a = strtoull(p, &end, 16);
			s = sym_lookup(&t, a, &off, &size);
			if (!s)
				printf("0x%" PRIx64 " (?)", a);
			else if (size)
				printf("%s+0x%" PRIx64 "/0x%" PRIx64, s->name, off, size);
			else
				printf("%s+0x%" PRIx64, s->name, off);
			p = end;
		}
	}
	symtab_free(&t);
	return 0;
}
