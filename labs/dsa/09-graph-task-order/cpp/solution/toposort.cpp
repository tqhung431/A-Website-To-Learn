#include <algorithm>

#include "graph.hpp"

std::vector<unsigned> toposort(const Graph &g)
{
	std::vector<unsigned> indeg(g.size(), 0), order;
	std::size_t head = 0; // order doubles as the FIFO queue: [head, end) is waiting

	order.reserve(g.size());
	for (const Edge &e : g.edges())
		indeg[e.to]++;
	for (unsigned v = 0; v < g.size(); v++)
		if (indeg[v] == 0)
			order.push_back(v);
	while (head < order.size()) {
		unsigned v = order[head++];

		for (unsigned w : g.out(v))
			if (--indeg[w] == 0)
				order.push_back(w);
	}
	return order;
}

namespace {

enum class Color : unsigned char { white, gray, black };

struct Dfs {
	const Graph &g;
	std::vector<Color> color;
	std::vector<unsigned> parent;

	// Returns the node that closes a cycle, or -1.
	long visit(unsigned v)
	{
		color[v] = Color::gray; // on the current path
		for (unsigned w : g.out(v)) {
			if (color[w] == Color::gray) { // back edge v -> w: w ... v -> w is a cycle
				parent[w] = v;
				return w;
			}
			if (color[w] == Color::white) {
				parent[w] = v;
				if (long c = visit(w); c >= 0)
					return c;
			}
		}
		color[v] = Color::black; // finished: no cycle through v
		return -1;
	}
};

} // namespace

std::vector<unsigned> find_cycle(const Graph &g)
{
	Dfs d{ g, std::vector<Color>(g.size(), Color::white), std::vector<unsigned>(g.size()) };

	for (unsigned s = 0; s < g.size(); s++) {
		if (d.color[s] != Color::white)
			continue;
		long w = d.visit(s);
		if (w < 0)
			continue;
		// Walk parent links back from the node that closed the cycle until w.
		std::vector<unsigned> cycle;
		unsigned v = d.parent[w];
		cycle.push_back(v);
		while (v != (unsigned)w) {
			v = d.parent[v];
			cycle.push_back(v);
		}
		std::reverse(cycle.begin(), cycle.end()); // it was backwards (w last)
		return cycle;
	}
	return {};
}
