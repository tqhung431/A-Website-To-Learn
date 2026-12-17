#include <errno.h>
#include <string.h>

#include "graph.h"

/*
 * TODO (Lab 5.1).
 *
 * graph_toposort (Kahn): count the in-degree of every node (each adj[] entry is the
 * target of one edge). Put every node with in-degree 0 into a FIFO queue in index
 * order — order[] itself can be the queue. Repeatedly take the front node v and, for
 * each out-edge v -> w (adj[off[v] .. off[v+1])), decrement indeg[w]; when it reaches
 * 0, append w. If fewer than g->n nodes came out, the rest are on or behind a cycle.
 *
 * graph_find_cycle: DFS with three colours. WHITE = not visited, GRAY = on the current
 * DFS path, BLACK = finished. Meeting a GRAY node w from v means the edge v -> w closes
 * a cycle: record parent[] on the way down and walk it back from v to w.
 * Return the cycle in edge order (cycle[i] -> cycle[i+1]).
 */

int graph_toposort(const struct graph *g, unsigned *order)
{
	(void)g;
	(void)order;
	return -ENOSYS;
}

int graph_find_cycle(const struct graph *g, unsigned *cycle)
{
	(void)g;
	(void)cycle;
	return -ENOSYS;
}
