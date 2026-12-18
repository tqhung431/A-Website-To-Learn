#include <algorithm>

#include "graph.hpp"

// TODO (Lab 5.1).
//
// toposort (Kahn): count the in-degree of every node (every edge adds one to its target).
// Put every node with in-degree 0 into a FIFO queue in index order: the result vector
// itself can be the queue, with an index `head` for the front. Repeatedly take the front
// node v and, for each w in g.out(v), decrement indeg[w]; when it reaches 0, append w.
// If fewer than g.size() nodes came out, the rest are on or behind a cycle.
//
// find_cycle: DFS with three colours. white = not visited, gray = on the current DFS path,
// black = finished. Meeting a gray node w from v means the edge v -> w closes a cycle:
// record parent[] on the way down and walk it back from v to w. Return the cycle in edge
// order (c[i] -> c[i+1]). A small struct holding g, color and parent, with a recursive
// member function, keeps the state in one place.

std::vector<unsigned> toposort(const Graph &g)
{
	(void)g;
	return {};
}

std::vector<unsigned> find_cycle(const Graph &g)
{
	(void)g;
	return {};
}
