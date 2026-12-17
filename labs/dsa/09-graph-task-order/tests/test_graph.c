#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "check.h"
#include "graph.h"

static struct graph g; /* about 330 KiB: static, not on the stack */
static unsigned buf[G_MAX_NODES], pos[G_MAX_NODES];

static void build(const char *spec) /* "a>b b>c ..." */
{
	char tmp[2048], *tok;

	graph_init(&g);
	snprintf(tmp, sizeof(tmp), "%s", spec);
	for (tok = strtok(tmp, " "); tok; tok = strtok(NULL, " ")) {
		char *gt = strchr(tok, '>');

		if (!gt) {
			graph_node(&g, tok);
			continue;
		}
		*gt = '\0';
		int a = graph_node(&g, tok), b = graph_node(&g, gt + 1);
		graph_edge(&g, (unsigned)a, (unsigned)b);
	}
	graph_finish(&g);
}

/* Every node exactly once, and every edge pointing forward. */
static int valid_order(const unsigned *order)
{
	for (unsigned v = 0; v < g.n; v++)
		pos[v] = G_MAX_NODES;
	for (unsigned i = 0; i < g.n; i++) {
		if (order[i] >= g.n || pos[order[i]] != G_MAX_NODES)
			return 0;
		pos[order[i]] = i;
	}
	for (unsigned e = 0; e < g.m; e++)
		if (pos[g.efrom[e]] >= pos[g.eto[e]])
			return 0;
	return 1;
}

static int has_edge(unsigned a, unsigned b)
{
	for (unsigned i = g.off[a]; i < g.off[a + 1]; i++)
		if (g.adj[i] == b)
			return 1;
	return 0;
}

/* k > 0 distinct nodes, each with an edge to the next and the last back to the first. */
static int valid_cycle(const unsigned *c, int k)
{
	if (k <= 0 || (unsigned)k > g.n)
		return 0;
	for (int i = 0; i < k; i++) {
		for (int j = 0; j < i; j++)
			if (c[i] == c[j])
				return 0;
		if (c[i] >= g.n || !has_edge(c[i], c[(i + 1) % k]))
			return 0;
	}
	return 1;
}

TEST(chain_and_diamond)
{
	build("fetch>unpack unpack>patch patch>configure configure>compile");
	CHECK_EQ(graph_toposort(&g, buf), 5);
	CHECK(valid_order(buf));
	build("d c b a a>b a>c b>d c>d"); /* d c b a: indexes 0..3, edges form a diamond */
	CHECK_EQ(graph_toposort(&g, buf), 4);
	CHECK(valid_order(buf));
	CHECK_EQ(graph_find_cycle(&g, buf), 0);
}

TEST(ties_come_out_in_index_order)
{
	/* No edges at all, then a fan-out: the FIFO order is fully determined. */
	build("n0 n1 n2 n3 n4 n0>n4 n0>n3");
	CHECK_EQ(graph_toposort(&g, buf), 5);
	CHECK(buf[0] == 0 && buf[1] == 1 && buf[2] == 2 && buf[3] == 4 && buf[4] == 3);
}

TEST(cycle_is_reported)
{
	unsigned c[G_MAX_NODES];
	int k;

	build("a>b b>c c>d d>b x>a d>y");
	CHECK_EQ(graph_toposort(&g, buf), -ELOOP);
	k = graph_find_cycle(&g, c);
	CHECK_EQ(k, 3); /* b -> c -> d -> b; a, x, y are not on it */
	CHECK(valid_cycle(c, k));
}

TEST(self_loop)
{
	unsigned c[G_MAX_NODES];
	int k;

	build("a>b b>b");
	CHECK_EQ(graph_toposort(&g, buf), -ELOOP);
	k = graph_find_cycle(&g, c);
	CHECK_EQ(k, 1);
	CHECK(k == 1 && c[0] == 1);
}

TEST(sample_image_tasks)
{
	FILE *f = fopen("samples/image.tasks", "r");
	int fetch_z = -1, inst_z = -1, conf_o = -1, rootfs = -1;

	CHECK(f != NULL);
	if (!f)
		return;
	graph_init(&g);
	CHECK_EQ(graph_load(&g, f), 0);
	fclose(f);
	CHECK_EQ(g.n, 35);
	CHECK_EQ(graph_toposort(&g, buf), 35);
	CHECK(valid_order(buf));
	for (unsigned i = 0; i < g.n; i++) {
		const char *s = g.name[buf[i]];

		if (!strcmp(s, "zlib.do_fetch"))
			fetch_z = (int)i;
		if (!strcmp(s, "zlib.do_install"))
			inst_z = (int)i;
		if (!strcmp(s, "openssl.do_configure"))
			conf_o = (int)i;
		if (!strcmp(s, "core-image-mylab.do_rootfs"))
			rootfs = (int)i;
	}
	CHECK(fetch_z == 0);
	CHECK(inst_z >= 0 && inst_z < conf_o);
	CHECK_EQ(rootfs, 32); /* only do_image and do_image_complete come after it */
}

/* Random DAGs (edges from lower to higher hidden rank), then one back edge added. */
TEST(random_graphs)
{
	static unsigned rank[G_MAX_NODES], c[G_MAX_NODES];
	int bad = 0;

	srand(17);
	for (int round = 0; round < 20 && !bad; round++) {
		unsigned n = 200 + (unsigned)(rand() % 1500), m = n * 4;
		char name[16];
		int k;

		graph_init(&g);
		for (unsigned i = 0; i < n; i++) {
			snprintf(name, sizeof(name), "t%u", i);
			graph_node(&g, name);
			rank[i] = i;
		}
		for (unsigned i = n - 1; i > 0; i--) { /* hide the order: shuffle ranks */
			unsigned j = (unsigned)rand() % (i + 1), t = rank[i];

			rank[i] = rank[j];
			rank[j] = t;
		}
		for (unsigned e = 0; e < m; e++) {
			unsigned a = (unsigned)rand() % n, b = (unsigned)rand() % n;

			if (rank[a] < rank[b])
				graph_edge(&g, a, b);
			else if (rank[a] > rank[b])
				graph_edge(&g, b, a);
		}
		graph_finish(&g);
		if (graph_toposort(&g, buf) != (int)n || !valid_order(buf))
			bad++;
		if (graph_find_cycle(&g, c) != 0)
			bad++;
		/* Close a cycle: an edge from the last node in the order back to the first. */
		graph_edge(&g, buf[n - 1], buf[0]);
		graph_finish(&g);
		if (graph_toposort(&g, buf) != -ELOOP)
			bad++;
		k = graph_find_cycle(&g, c);
		if (!valid_cycle(c, k))
			bad++;
	}
	CHECK_EQ(bad, 0);
}

int main(void)
{
	RUN(chain_and_diamond);
	RUN(ties_come_out_in_index_order);
	RUN(cycle_is_reported);
	RUN(self_loop);
	RUN(sample_image_tasks);
	RUN(random_graphs);
	return check_summary();
}
