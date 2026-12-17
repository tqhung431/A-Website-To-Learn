#include "mesh.h"

int mesh_bfs(const struct mesh *m, unsigned src, int *dist, int *parent)
{
	unsigned queue[MESH_MAX], head = 0, tail = 0;

	for (unsigned v = 0; v < m->n; v++) {
		dist[v] = -1;
		parent[v] = -1;
	}
	dist[src] = 0;
	queue[tail++] = src;
	/* Each node enters the queue once (when first seen), so MESH_MAX slots suffice. */
	while (head < tail) {
		unsigned v = queue[head++];

		for (unsigned i = 0; i < m->deg[v]; i++) {
			unsigned w = m->nbr[v][i];

			if (dist[w] >= 0)
				continue; /* already seen: at the same or a smaller distance */
			dist[w] = dist[v] + 1;
			parent[w] = (int)v;
			queue[tail++] = w;
		}
	}
	return (int)tail;
}

int mesh_path(const int *parent, unsigned src, unsigned dst, unsigned *path)
{
	unsigned k = 0;
	int v = (int)dst;

	if (dst != src && parent[dst] < 0)
		return 0;
	while (v >= 0) { /* dst, ..., src: backwards */
		path[k++] = (unsigned)v;
		if ((unsigned)v == src)
			break;
		v = parent[v];
	}
	for (unsigned i = 0; i < k / 2; i++) {
		unsigned t = path[i];

		path[i] = path[k - 1 - i];
		path[k - 1 - i] = t;
	}
	return (int)k;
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
	while (d->parent[x] != x) {
		d->parent[x] = d->parent[d->parent[x]]; /* path halving: skip a generation */
		x = d->parent[x];
	}
	return x;
}

int dsu_union(struct dsu *d, unsigned a, unsigned b)
{
	unsigned ra = dsu_find(d, a), rb = dsu_find(d, b), t;

	if (ra == rb)
		return 0;
	if (d->size[ra] < d->size[rb]) { /* union by size: hang the smaller tree */
		t = ra;
		ra = rb;
		rb = t;
	}
	d->parent[rb] = ra;
	d->size[ra] += d->size[rb];
	return 1;
}

unsigned mesh_components(const struct mesh *m, struct dsu *d)
{
	unsigned count = m->n;

	dsu_init(d, m->n);
	for (unsigned v = 0; v < m->n; v++)
		for (unsigned i = 0; i < m->deg[v]; i++)
			count -= (unsigned)dsu_union(d, v, m->nbr[v][i]);
	return count;
}
