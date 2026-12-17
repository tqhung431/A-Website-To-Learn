#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "check.h"
#include "mesh.h"

static struct mesh m;
static struct dsu d;
static int dist[MESH_MAX], parent[MESH_MAX], ref[MESH_MAX];
static unsigned path[MESH_MAX];

/* path[0..k-1] goes src -> dst over real links. */
static int valid_path(const unsigned *p, int k, unsigned src, unsigned dst)
{
	if (k <= 0 || p[0] != src || p[k - 1] != dst)
		return 0;
	for (int i = 0; i + 1 < k; i++) {
		int ok = 0;

		for (unsigned j = 0; j < m.deg[p[i]]; j++)
			ok |= m.nbr[p[i]][j] == p[i + 1];
		if (!ok)
			return 0;
	}
	return 1;
}

TEST(chain_distances)
{
	mesh_init(&m, 10);
	for (unsigned i = 0; i + 1 < 10; i++)
		mesh_link(&m, i, i + 1);
	CHECK_EQ(mesh_bfs(&m, 0, dist, parent), 10);
	for (int i = 0; i < 10; i++)
		CHECK_EQ(dist[i], i);
	CHECK_EQ(parent[0], -1);
	CHECK_EQ(parent[9], 8);
	CHECK_EQ(mesh_path(parent, 0, 9, path), 10);
	CHECK(valid_path(path, 10, 0, 9));
	CHECK_EQ(mesh_path(parent, 0, 0, path), 1); /* a route to yourself is one node */
}

TEST(grid_is_manhattan_distance)
{
	enum { W = 40 };
	int bad = 0;

	mesh_init(&m, W * W);
	for (unsigned y = 0; y < W; y++)
		for (unsigned x = 0; x < W; x++) {
			if (x + 1 < W)
				mesh_link(&m, y * W + x, y * W + x + 1);
			if (y + 1 < W)
				mesh_link(&m, y * W + x, (y + 1) * W + x);
		}
	CHECK_EQ(mesh_bfs(&m, 0, dist, parent), W * W);
	for (unsigned v = 0; v < W * W; v++) {
		int k;

		if (dist[v] != (int)(v % W + v / W))
			bad++;
		k = mesh_path(parent, 0, v, path);
		if (k != dist[v] + 1 || !valid_path(path, k, 0, v))
			bad++;
	}
	CHECK_EQ(bad, 0);
}

TEST(unreachable_nodes)
{
	mesh_init(&m, 6);
	mesh_link(&m, 0, 1);
	mesh_link(&m, 1, 2);
	mesh_link(&m, 3, 4); /* 3-4 is an island, 5 is alone */
	CHECK_EQ(mesh_bfs(&m, 1, dist, parent), 3);
	CHECK(dist[3] == -1 && dist[4] == -1 && dist[5] == -1);
	CHECK(parent[4] == -1);
	CHECK_EQ(mesh_path(parent, 1, 4, path), 0);
	CHECK_EQ(mesh_components(&m, &d), 3);
}

/* Random meshes: BFS distances against repeated relaxation (Bellman-Ford with weight 1). */
TEST(random_meshes_match_relaxation)
{
	int bad = 0;

	srand(23);
	for (int round = 0; round < 10 && !bad; round++) {
		unsigned n = 300 + (unsigned)(rand() % 700), links = n * (1 + (unsigned)(rand() % 3));
		unsigned src = (unsigned)rand() % n;
		int changed = 1, reach = 0;

		mesh_init(&m, n);
		for (unsigned e = 0; e < links; e++)
			mesh_link(&m, (unsigned)rand() % n, (unsigned)rand() % n);
		for (unsigned v = 0; v < n; v++)
			ref[v] = v == src ? 0 : -1;
		while (changed) {
			changed = 0;
			for (unsigned v = 0; v < n; v++)
				for (unsigned i = 0; i < m.deg[v]; i++) {
					int w = (int)m.nbr[v][i];

					if (ref[w] >= 0 && (ref[v] < 0 || ref[w] + 1 < ref[v])) {
						ref[v] = ref[w] + 1;
						changed = 1;
					}
				}
		}
		for (unsigned v = 0; v < n; v++)
			reach += ref[v] >= 0;
		if (mesh_bfs(&m, src, dist, parent) != reach)
			bad++;
		for (unsigned v = 0; v < n; v++) {
			int k = mesh_path(parent, src, v, path);

			if (dist[v] != ref[v])
				bad++;
			else if (ref[v] >= 0 && (k != ref[v] + 1 || !valid_path(path, k, src, v)))
				bad++;
		}
	}
	CHECK_EQ(bad, 0);
}

TEST(dsu_union_find)
{
	dsu_init(&d, 8);
	CHECK_EQ(dsu_union(&d, 0, 1), 1);
	CHECK_EQ(dsu_union(&d, 2, 3), 1);
	CHECK_EQ(dsu_union(&d, 1, 0), 0); /* already together */
	CHECK_EQ(dsu_union(&d, 3, 1), 1);
	CHECK_EQ(dsu_find(&d, 0), dsu_find(&d, 2));
	CHECK(dsu_find(&d, 4) != dsu_find(&d, 0));
	CHECK_EQ(d.size[dsu_find(&d, 3)], 4);
	CHECK_EQ(d.size[dsu_find(&d, 7)], 1);
}

/* union(i + 1, i) in order (the new node first): union by size keeps every node within log2(n) of its root. */
TEST(dsu_stays_shallow)
{
	unsigned worst = 0;

	dsu_init(&d, MESH_MAX);
	for (unsigned i = 0; i + 1 < MESH_MAX; i++)
		dsu_union(&d, i + 1, i);
	for (unsigned v = 0; v < MESH_MAX; v++) {
		unsigned depth = 0;

		for (unsigned x = v; d.parent[x] != x && depth < MESH_MAX; x = d.parent[x])
			depth++; /* walk without compressing */
		if (depth > worst)
			worst = depth;
	}
	CHECK(worst <= 12); /* log2(4096) */
	CHECK_EQ(d.size[dsu_find(&d, 0)], MESH_MAX);
}

TEST(components_match_bfs)
{
	int bad = 0;

	srand(29);
	for (int round = 0; round < 10; round++) {
		unsigned n = 500 + (unsigned)(rand() % 1000), comps = 0;

		mesh_init(&m, n);
		for (unsigned e = 0; e < n * 2 / 3; e++)
			mesh_link(&m, (unsigned)rand() % n, (unsigned)rand() % n);
		/* Model: label propagation until stable. */
		for (unsigned v = 0; v < n; v++)
			ref[v] = (int)v;
		for (int changed = 1; changed;) {
			changed = 0;
			for (unsigned v = 0; v < n; v++)
				for (unsigned i = 0; i < m.deg[v]; i++)
					if (ref[m.nbr[v][i]] < ref[v]) {
						ref[v] = ref[m.nbr[v][i]];
						changed = 1;
					}
		}
		for (unsigned v = 0; v < n; v++)
			comps += ref[v] == (int)v;
		if (mesh_components(&m, &d) != comps)
			bad++;
		for (unsigned v = 0; v < n; v++)
			if ((dsu_find(&d, v) == dsu_find(&d, (unsigned)ref[v])) != 1)
				bad++;
	}
	CHECK_EQ(bad, 0);
}

TEST(sample_mesh_router_failure)
{
	FILE *f = fopen("samples/home.mesh", "r");
	int coord, stairs, attic, garage;

	CHECK(f != NULL);
	if (!f)
		return;
	CHECK_EQ(mesh_load(&m, f), 0);
	fclose(f);
	CHECK_EQ(m.n, 15);
	coord = mesh_find(&m, "coordinator");
	stairs = mesh_find(&m, "router-stairs");
	attic = mesh_find(&m, "router-attic");
	garage = mesh_find(&m, "temp-garage");
	CHECK_EQ(mesh_bfs(&m, (unsigned)coord, dist, parent), 15);
	CHECK_EQ(dist[garage], 5);
	CHECK_EQ(mesh_components(&m, &d), 1);
	mesh_isolate(&m, (unsigned)stairs); /* the stairs router loses power */
	CHECK_EQ(mesh_bfs(&m, (unsigned)coord, dist, parent), 7);
	CHECK(dist[attic] == -1 && dist[garage] == -1);
	CHECK_EQ(mesh_components(&m, &d), 4); /* main part, attic+garage, temp-bedroom, the dead router */
}

int main(void)
{
	RUN(chain_distances);
	RUN(grid_is_manhattan_distance);
	RUN(unreachable_nodes);
	RUN(random_meshes_match_relaxation);
	RUN(dsu_union_find);
	RUN(dsu_stays_shallow);
	RUN(components_match_bfs);
	RUN(sample_mesh_router_failure);
	return check_summary();
}
