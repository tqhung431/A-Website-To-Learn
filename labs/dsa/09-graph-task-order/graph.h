/*
 * Directed graph with fixed capacity, stored as an edge list and then as CSR
 * ("compressed sparse row"): the out-edges of node v are adj[off[v] .. off[v + 1]).
 * Edge a -> b means "a must run before b", like a BitBake task dependency.
 */
#ifndef GRAPH_H
#define GRAPH_H

#include <stdio.h>

#define G_MAX_NODES 2048
#define G_MAX_EDGES 16384
#define G_NAME 64

struct graph {
	unsigned n, m;
	char name[G_MAX_NODES][G_NAME];
	unsigned efrom[G_MAX_EDGES], eto[G_MAX_EDGES]; /* in the order they were added */
	unsigned off[G_MAX_NODES + 1];                /* filled by graph_finish() */
	unsigned adj[G_MAX_EDGES];
};

/* Given (graph_common.c). */
void graph_init(struct graph *g);
int graph_node(struct graph *g, const char *name);              /* index; adds if new; -ENOSPC */
int graph_edge(struct graph *g, unsigned before, unsigned after); /* 0 or -ENOSPC */
void graph_finish(struct graph *g);                              /* build off[] and adj[] */
/* Read lines "task: dep dep ..." (each dep runs before task). Returns 0, -1 (open), -ENOSPC. */
int graph_load(struct graph *g, FILE *f);

/*
 * Lab 5.1 (toposort.c), on a finished graph.
 *
 * Kahn's algorithm: write an order in which every edge goes forward. Nodes that are
 * ready at the same time come out in index order first, then in the order they
 * became ready (a FIFO queue). Returns g->n on success, or -ELOOP if the graph has a
 * cycle (order[] then holds the nodes that could be scheduled).
 */
int graph_toposort(const struct graph *g, unsigned *order);

/*
 * Find one cycle with depth-first search. Writes its nodes to cycle[] so that
 * cycle[i] -> cycle[i + 1] and cycle[k - 1] -> cycle[0] are edges. Returns k, or 0 if
 * the graph is acyclic. `cycle` has room for g->n entries.
 */
int graph_find_cycle(const struct graph *g, unsigned *cycle);

#endif
