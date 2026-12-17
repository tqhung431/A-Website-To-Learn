/*
 * cfgcheck: find CONFIG_ symbols in a fragment that do not exist, and suggest the
 * closest known name.   cfgcheck KNOWN_SYMBOLS FRAGMENT
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ediff.h"

#define MAXSYM 8192

static char names[MAXSYM][64];
static const char *dict[MAXSYM];
static size_t row[2 * 65];

int main(int argc, char **argv)
{
	FILE *f;
	char line[256];
	size_t n = 0;
	int unknown = 0;

	if (argc != 3 || !(f = fopen(argv[1], "r"))) {
		fprintf(stderr, "usage: %s KNOWN_SYMBOLS FRAGMENT\n", argv[0]);
		return 2;
	}
	while (n < MAXSYM && fgets(line, sizeof(line), f))
		if (sscanf(line, "%63[A-Za-z0-9_]", names[n]) == 1 && strncmp(names[n], "CONFIG_", 7) == 0) {
			dict[n] = names[n];
			n++;
		}
	fclose(f);
	if (!(f = fopen(argv[2], "r"))) {
		fprintf(stderr, "cannot open %s\n", argv[2]);
		return 2;
	}
	for (int lineno = 1; fgets(line, sizeof(line), f); lineno++) {
		char sym[64];
		long s;
		size_t i;

		if (sscanf(line, "CONFIG_%55[A-Za-z0-9_]", sym + 7) != 1 &&
		    sscanf(line, "# CONFIG_%55[A-Za-z0-9_] is not set", sym + 7) != 1)
			continue;
		memcpy(sym, "CONFIG_", 7);
		for (i = 0; i < n && strcmp(dict[i], sym); i++)
			;
		if (i < n)
			continue;
		unknown++;
		s = suggest(sym, dict, n, 2, row);
		if (s >= 0)
			printf("%s:%d: %s is not a known symbol; did you mean %s?\n", argv[2], lineno, sym, dict[s]);
		else
			printf("%s:%d: %s is not a known symbol\n", argv[2], lineno, sym);
	}
	fclose(f);
	printf("%zu known symbols, %d unknown in %s\n", n, unknown, argv[2]);
	return unknown ? 1 : 0;
}
