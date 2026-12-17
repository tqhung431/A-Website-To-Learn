#define _POSIX_C_SOURCE 200809L /* strdup */
/* minidiff: line diff of two files from the LCS table.   minidiff OLD NEW */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ediff.h"

#define MAXL 2000

static char *read_lines(const char *path, char **lines, size_t *n)
{
	FILE *f = fopen(path, "r");
	char buf[512];

	*n = 0;
	if (!f)
		return NULL;
	while (*n < MAXL && fgets(buf, sizeof(buf), f)) {
		buf[strcspn(buf, "\n")] = '\0';
		lines[(*n)++] = strdup(buf);
	}
	fclose(f);
	return lines[0];
}

int main(int argc, char **argv)
{
	static char *a[MAXL], *b[MAXL];
	size_t na, nb, k, changes = 0;
	uint32_t *table;
	struct edit *e;

	if (argc != 3 || !read_lines(argv[1], a, &na) || !read_lines(argv[2], b, &nb)) {
		fprintf(stderr, "usage: %s OLD NEW\n", argv[0]);
		return 2;
	}
	table = malloc((na + 1) * (nb + 1) * sizeof(*table));
	e = malloc((na + nb) * sizeof(*e));
	k = line_diff((const char *const *)a, na, (const char *const *)b, nb, table, e);
	printf("--- %s\n+++ %s\n", argv[1], argv[2]);
	for (size_t i = 0; i < k; i++) {
		const char *s = e[i].op == '+' ? b[e[i].bi] : a[e[i].ai];

		printf("%c%s\n", e[i].op, s);
		changes += e[i].op != ' ';
	}
	printf("%zu lines changed, LCS table %zu bytes\n", changes, (na + 1) * (nb + 1) * sizeof(*table));
	for (size_t i = 0; i < na; i++)
		free(a[i]);
	for (size_t i = 0; i < nb; i++)
		free(b[i]);
	free(table);
	free(e);
	return changes ? 1 : 0;
}
