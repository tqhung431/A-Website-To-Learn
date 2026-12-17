#include <errno.h>
#include <string.h>

#include "graph.h"

int graph_toposort(const struct graph *g, unsigned *order)
{
	unsigned indeg[G_MAX_NODES];
	unsigned head = 0, tail = 0; /* order[] doubles as the FIFO queue */

	memset(indeg, 0, sizeof(indeg[0]) * g->n);
	for (unsigned e = 0; e < g->m; e++)
		indeg[g->adj[e]]++;
	for (unsigned v = 0; v < g->n; v++)
		if (indeg[v] == 0)
			order[tail++] = v;
	while (head < tail) {
		unsigned v = order[head++];

		for (unsigned i = g->off[v]; i < g->off[v + 1]; i++)
			if (--indeg[g->adj[i]] == 0)
				order[tail++] = g->adj[i];
	}
	return tail == g->n ? (int)g->n : -ELOOP;
}

enum { WHITE, GRAY, BLACK };

/* Recursive DFS. Returns the index of the node that closes a cycle, or -1. */
static int dfs(const struct graph *g, unsigned v, unsigned char *color, unsigned *parent)
{
	color[v] = GRAY; /* on the current path */
	for (unsigned i = g->off[v]; i < g->off[v + 1]; i++) {
		unsigned w = g->adj[i];

		if (color[w] == GRAY) { /* back edge v -> w: w ... v -> w is a cycle */
			parent[w] = v;
			return (int)w;
		}
		if (color[w] == WHITE) {
			int c;

			parent[w] = v;
			c = dfs(g, w, color, parent);
			if (c >= 0)
				return c;
		}
	}
	color[v] = BLACK; /* finished: no cycle through v */
	return -1;
}

int graph_find_cycle(const struct graph *g, unsigned *cycle)
{
	unsigned char color[G_MAX_NODES];
	unsigned parent[G_MAX_NODES];

	memset(color, WHITE, g->n);
	for (unsigned s = 0; s < g->n; s++) {
		int w;
		unsigned k = 0, v;

		if (color[s] != WHITE)
			continue;
		w = dfs(g, s, color, parent);
		if (w < 0)
			continue;
		/* Walk parent links back from the node that closed the cycle until w. */
		v = parent[(unsigned)w];
		cycle[k++] = v;
		while (v != (unsigned)w) {
			v = parent[v];
			cycle[k++] = v;
		}
		/* cycle[] is now backwards (w last); reverse so edges point forward. */
		for (unsigned i = 0; i < k / 2; i++) {
			unsigned t = cycle[i];

			cycle[i] = cycle[k - 1 - i];
			cycle[k - 1 - i] = t;
		}
		return (int)k;
	}
	return 0;
}
