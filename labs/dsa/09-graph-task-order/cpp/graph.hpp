// Directed graph, stored as an edge list and then as CSR ("compressed sparse row"): the
// out-edges of node v are adj_[off_[v] .. off_[v + 1]). Edge a -> b means "a must run
// before b", like a BitBake task dependency.
#ifndef GRAPH_HPP
#define GRAPH_HPP

#include <istream>
#include "span.hpp"
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

struct Edge {
	unsigned from, to;
};

// Given (graph_common.cpp).
class Graph {
public:
	unsigned node(std::string_view name);       // index of name; added if new
	void edge(unsigned before, unsigned after); // before -> after
	void finish();                              // build the CSR arrays: call after the last edge
	void load(std::istream &in);                // lines "task: dep dep ..." (each dep runs before task), then finish()

	unsigned size() const { return (unsigned)names_.size(); }
	const std::string &name(unsigned v) const { return names_[v]; }
	lab::span<const Edge> edges() const { return edges_; } // in the order they were added

	// Out-neighbours of v. Valid after finish().
	lab::span<const unsigned> out(unsigned v) const
	{
		return lab::span(adj_).subspan(off_[v], off_[v + 1] - off_[v]);
	}

private:
	std::vector<std::string> names_;
	std::unordered_map<std::string, unsigned> index_;
	std::vector<Edge> edges_;
	std::vector<unsigned> off_, adj_;
};

// Lab 5.1 (toposort.cpp), on a finished graph.

// Kahn's algorithm: an order in which every edge goes forward. Nodes that are ready at the
// same time come out in index order first, then in the order they became ready (a FIFO
// queue). If the graph has a cycle, the result is SHORTER than g.size(): it holds only the
// nodes that could be scheduled.
std::vector<unsigned> toposort(const Graph &g);

// One cycle, found with depth-first search: c[i] -> c[i + 1] and c.back() -> c.front()
// are edges. Empty if the graph is acyclic.
std::vector<unsigned> find_cycle(const Graph &g);

#endif
