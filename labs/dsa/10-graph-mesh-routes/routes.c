#include "mesh.h"

/*
 * TODO (Lab 5.2).
 *
 * mesh_bfs: set every dist to -1 and parent to -1, then dist[src] = 0 and push src on
 *   a FIFO queue (a local array of MESH_MAX). Pop v; for each neighbour w with
 *   dist[w] == -1: dist[w] = dist[v] + 1, parent[w] = v, push w. Mark w when you PUSH
 *   it, not when you pop it, or nodes enter the queue many times.
 * mesh_path: follow parent[] from dst back to src, then reverse.
 *
 * dsu_find: while parent[x] != x: parent[x] = parent[parent[x]]; x = parent[x];
 * dsu_union: find both roots; if equal return 0; otherwise hang the root of the
 *   SMALLER set under the other one, add the sizes, return 1.
 * mesh_components: start with n components; every successful union removes one.
 */

int mesh_bfs(const struct mesh *m, unsigned src, int *dist, int *parent)
{
	for (unsigned v = 0; v < m->n; v++) {
		dist[v] = -1;
		parent[v] = -1;
	}
	(void)src;
	return 0;
}

int mesh_path(const int *parent, unsigned src, unsigned dst, unsigned *path)
{
	(void)parent;
	(void)src;
	(void)dst;
	(void)path;
	return 0;
}

void dsu_init(struct dsu *d, unsigned n)
{
	d->n = n;
	for (unsigned i = 0; i < n; i++) {
		d->parent[i] = i;
		d->size[i] = 1;
	}
}

unsigned dsu_find(struct dsu *d, unsigned x)
{
	(void)d;
	return x;
}

int dsu_union(struct dsu *d, unsigned a, unsigned b)
{
	(void)d;
	(void)a;
	(void)b;
	return 0;
}

unsigned mesh_components(const struct mesh *m, struct dsu *d)
{
	dsu_init(d, m->n);
	return 0;
}
