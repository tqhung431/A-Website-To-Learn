/*
 * meshroute: hop counts and routes from the coordinator, optionally after a node fails.
 *   meshroute FILE [FAILED_NODE...]
 */
#include <stdio.h>

#include "mesh.h"

static struct mesh m;
static struct dsu d;
static int dist[MESH_MAX], parent[MESH_MAX];
static unsigned path[MESH_MAX];

int main(int argc, char **argv)
{
	FILE *f;
	int src, reach;

	if (argc < 2 || !(f = fopen(argv[1], "r"))) {
		fprintf(stderr, "usage: %s FILE [FAILED_NODE...]\n", argv[0]);
		return 2;
	}
	if (mesh_load(&m, f) < 0) {
		fprintf(stderr, "%s: mesh too large\n", argv[1]);
		return 2;
	}
	fclose(f);
	for (int i = 2; i < argc; i++) {
		int v = mesh_find(&m, argv[i]);

		if (v < 0) {
			fprintf(stderr, "no node %s\n", argv[i]);
			return 2;
		}
		mesh_isolate(&m, (unsigned)v);
		printf("failed: %s\n", argv[i]);
	}
	src = mesh_find(&m, "coordinator");
	if (src < 0)
		src = 0;
	reach = mesh_bfs(&m, (unsigned)src, dist, parent);
	printf("%-16s %4s  %s\n", "node", "hops", "route");
	for (unsigned v = 0; v < m.n; v++) {
		int k = mesh_path(parent, (unsigned)src, v, path);

		if (!k) {
			printf("%-16s %4s  UNREACHABLE\n", m.name[v], "-");
			continue;
		}
		printf("%-16s %4d  ", m.name[v], dist[v]);
		for (int i = 0; i < k; i++)
			printf("%s%s", i ? " > " : "", m.name[path[i]]);
		printf("\n");
	}
	printf("%d of %u nodes reachable, %u connected components\n", reach, m.n,
	       mesh_components(&m, &d));
	return reach == (int)m.n ? 0 : 1;
}
