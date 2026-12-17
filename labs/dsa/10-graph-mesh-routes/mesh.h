/*
 * A wireless mesh (Zigbee / Thread / BLE mesh style) as an undirected graph with
 * fixed-size adjacency lists: a radio only hears a handful of neighbours.
 */
#ifndef MESH_H
#define MESH_H

#include <stdio.h>

#define MESH_MAX 4096
#define MESH_DEG 16
#define MESH_NAME 24

struct mesh {
	unsigned n;
	unsigned deg[MESH_MAX];
	unsigned nbr[MESH_MAX][MESH_DEG];
	char name[MESH_MAX][MESH_NAME];
};

/* Given (mesh_common.c). */
void mesh_init(struct mesh *m, unsigned n);           /* n nodes, no links, names "n<i>" */
int mesh_link(struct mesh *m, unsigned a, unsigned b);  /* both ways; 0, -EEXIST, -ENOSPC, -EINVAL */
void mesh_isolate(struct mesh *m, unsigned v);        /* remove every link of v (node failed) */
int mesh_load(struct mesh *m, FILE *f);               /* lines "nameA nameB"; 0 or -ENOSPC */
int mesh_find(const struct mesh *m, const char *name); /* index or -1 */

/*
 * Lab 5.2 (routes.c).
 *
 * Breadth-first search from src. dist[v] = hop count (-1 if unreachable), parent[v] =
 * previous node on a shortest route (-1 for src and unreachable nodes).
 * Returns the number of reachable nodes, src included.
 */
int mesh_bfs(const struct mesh *m, unsigned src, int *dist, int *parent);

/* Route src -> dst from a BFS parent[] array into path[] (src first). Returns the number
 * of nodes on it, 0 if dst is unreachable. */
int mesh_path(const int *parent, unsigned src, unsigned dst, unsigned *path);

/* Disjoint-set union ("union-find"). */
struct dsu {
	unsigned parent[MESH_MAX];
	unsigned size[MESH_MAX]; /* valid for roots: number of nodes in the set */
	unsigned n;
};

void dsu_init(struct dsu *d, unsigned n);
unsigned dsu_find(struct dsu *d, unsigned x);          /* root of x's set, with path halving */
int dsu_union(struct dsu *d, unsigned a, unsigned b);  /* 1 if two sets merged, 0 if already one */

/* Number of connected components of the mesh, using a dsu (left filled in for the caller). */
unsigned mesh_components(const struct mesh *m, struct dsu *d);

#endif
