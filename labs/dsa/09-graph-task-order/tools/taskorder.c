/*
 * taskorder: print a run order for task dependencies, or the cycle that prevents one.
 *   taskorder FILE      lines "task: dep dep ...", each dep runs before task
 */
#include <errno.h>
#include <stdio.h>

#include "graph.h"

static struct graph g;
static unsigned buf[G_MAX_NODES];

int main(int argc, char **argv)
{
	FILE *f;
	int n;

	if (argc != 2 || !(f = fopen(argv[1], "r"))) {
		fprintf(stderr, "usage: %s FILE\n", argv[0]);
		return 2;
	}
	graph_init(&g);
	if (graph_load(&g, f) < 0) {
		fprintf(stderr, "%s: graph too large\n", argv[1]);
		return 2;
	}
	fclose(f);
	n = graph_toposort(&g, buf);
	if (n == (int)g.n) {
		for (unsigned i = 0; i < g.n; i++)
			printf("%3u  %s\n", i + 1, g.name[buf[i]]);
		printf("%u tasks, %u dependencies\n", g.n, g.m);
		return 0;
	}
	n = graph_find_cycle(&g, buf);
	fprintf(stderr, "ERROR: dependency loop of %d tasks:\n", n);
	for (int i = 0; i < n; i++)
		fprintf(stderr, "  %s ->\n", g.name[buf[i]]);
	if (n > 0)
		fprintf(stderr, "  %s\n", g.name[buf[0]]);
	return 1;
}
