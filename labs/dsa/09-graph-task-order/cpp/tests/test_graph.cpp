#include <algorithm>
#include <fstream>
#include <numeric>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include "check.h"
#include "graph.hpp"

static Graph build(const std::string &spec) // "a>b b>c ..."
{
	Graph g;
	std::istringstream in(spec);
	std::string tok;

	while (in >> tok) {
		auto gt = tok.find('>');

		if (gt == std::string::npos) {
			g.node(tok);
			continue;
		}
		unsigned a = g.node(tok.substr(0, gt)), b = g.node(tok.substr(gt + 1));
		g.edge(a, b);
	}
	g.finish();
	return g;
}

// Every node exactly once, and every edge pointing forward.
static bool valid_order(const Graph &g, const std::vector<unsigned> &order)
{
	std::vector<unsigned> pos(g.size(), g.size());

	if (order.size() != g.size())
		return false;
	for (unsigned i = 0; i < order.size(); i++) {
		if (order[i] >= g.size() || pos[order[i]] != g.size())
			return false;
		pos[order[i]] = i;
	}
	for (const Edge &e : g.edges())
		if (pos[e.from] >= pos[e.to])
			return false;
	return true;
}

static bool has_edge(const Graph &g, unsigned a, unsigned b)
{
	auto out = g.out(a);
	return std::find(out.begin(), out.end(), b) != out.end();
}

// Distinct nodes, each with an edge to the next and the last back to the first.
static bool valid_cycle(const Graph &g, const std::vector<unsigned> &c)
{
	if (c.empty() || c.size() > g.size())
		return false;
	for (std::size_t i = 0; i < c.size(); i++) {
		if (std::count(c.begin(), c.end(), c[i]) != 1)
			return false;
		if (c[i] >= g.size() || !has_edge(g, c[i], c[(i + 1) % c.size()]))
			return false;
	}
	return true;
}

TEST(chain_and_diamond)
{
	Graph g = build("fetch>unpack unpack>patch patch>configure configure>compile");
	CHECK(valid_order(g, toposort(g)));
	g = build("d c b a a>b a>c b>d c>d"); // d c b a: indexes 0..3, edges form a diamond
	CHECK(valid_order(g, toposort(g)));
	CHECK(find_cycle(g).empty());
}

TEST(ties_come_out_in_index_order)
{
	// No edges at all, then a fan-out: the FIFO order is fully determined.
	Graph g = build("n0 n1 n2 n3 n4 n0>n4 n0>n3");
	CHECK(toposort(g) == std::vector<unsigned>({ 0, 1, 2, 4, 3 }));
}

TEST(cycle_is_reported)
{
	Graph g = build("a>b b>c c>d d>b x>a d>y");
	CHECK(toposort(g).size() < g.size());
	auto c = find_cycle(g);
	CHECK_EQ(c.size(), 3); // b -> c -> d -> b; a, x, y are not on it
	CHECK(valid_cycle(g, c));
}

TEST(self_loop)
{
	Graph g = build("a>b b>b");
	CHECK(toposort(g).size() < g.size());
	CHECK(find_cycle(g) == std::vector<unsigned>({ 1 }));
}

TEST(sample_image_tasks)
{
	std::ifstream f("../samples/image.tasks");
	Graph g;
	long fetch_z = -1, inst_z = -1, conf_o = -1, rootfs = -1;

	CHECK(f.good());
	if (!f)
		return;
	g.load(f);
	CHECK_EQ(g.size(), 35);
	auto order = toposort(g);
	CHECK(valid_order(g, order));
	for (std::size_t i = 0; i < order.size(); i++) {
		const std::string &s = g.name(order[i]);

		if (s == "zlib.do_fetch")
			fetch_z = (long)i;
		if (s == "zlib.do_install")
			inst_z = (long)i;
		if (s == "openssl.do_configure")
			conf_o = (long)i;
		if (s == "core-image-mylab.do_rootfs")
			rootfs = (long)i;
	}
	CHECK(fetch_z == 0);
	CHECK(inst_z >= 0 && inst_z < conf_o);
	CHECK_EQ(rootfs, 32); // only do_image and do_image_complete come after it
}

// Random DAGs (edges from lower to higher hidden rank), then one back edge added.
TEST(random_graphs)
{
	std::mt19937 rng(17);
	int bad = 0;

	for (int round = 0; round < 20 && !bad; round++) {
		unsigned n = 200 + rng() % 1500, m = n * 4;
		std::vector<unsigned> rank(n);
		Graph g;

		for (unsigned i = 0; i < n; i++)
			g.node("t" + std::to_string(i));
		std::iota(rank.begin(), rank.end(), 0u);
		std::shuffle(rank.begin(), rank.end(), rng); // hide the order
		for (unsigned e = 0; e < m; e++) {
			unsigned a = rng() % n, b = rng() % n;

			if (rank[a] < rank[b])
				g.edge(a, b);
			else if (rank[a] > rank[b])
				g.edge(b, a);
		}
		g.finish();
		auto order = toposort(g);
		if (!valid_order(g, order))
			bad++;
		if (!find_cycle(g).empty())
			bad++;
		if (order.size() != n)
			continue;
		// Close a cycle: an edge from the last node in the order back to the first.
		g.edge(order.back(), order.front());
		g.finish();
		if (toposort(g).size() == n)
			bad++;
		if (!valid_cycle(g, find_cycle(g)))
			bad++;
	}
	CHECK_EQ(bad, 0);
}

int main()
{
	RUN(chain_and_diamond);
	RUN(ties_come_out_in_index_order);
	RUN(cycle_is_reported);
	RUN(self_loop);
	RUN(sample_image_tasks);
	RUN(random_graphs);
	return check_summary();
}
