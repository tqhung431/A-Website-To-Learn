// A wireless mesh (Zigbee / Thread / BLE mesh style) as an undirected graph. A radio only
// hears a handful of neighbours, so every node has at most mesh_deg links.
#ifndef MESH_HPP
#define MESH_HPP

#include <cstddef>
#include <istream>
#include <optional>
#include "span.hpp"
#include <string>
#include <string_view>
#include <vector>

inline constexpr std::size_t mesh_deg = 16;

enum class LinkResult { ok, exists, full, invalid };

// Given (mesh_common.cpp).
class Mesh {
public:
	explicit Mesh(unsigned n = 0);                // n nodes, no links, names "n<i>"
	LinkResult link(unsigned a, unsigned b);      // both ways
	void isolate(unsigned v);                     // remove every link of v (node failed)
	void load(std::istream &in);                  // lines "nameA nameB"; replaces the mesh
	std::optional<unsigned> find(std::string_view name) const;

	unsigned size() const { return (unsigned)nbr_.size(); }
	lab::span<const unsigned> neighbours(unsigned v) const { return nbr_[v]; }

private:
	unsigned node(std::string_view name);         // index; added if new
	std::vector<std::vector<unsigned>> nbr_;
	std::vector<std::string> name_;
};

// Lab 5.2 (routes.cpp).

struct BfsResult {
	std::vector<int> dist;   // hop count from src, -1 if unreachable
	std::vector<int> parent; // previous node on a shortest route; -1 for src and unreachable nodes
	unsigned reached = 0;    // number of reachable nodes, src included
};

// Breadth-first search from src.
BfsResult mesh_bfs(const Mesh &m, unsigned src);

// The route src -> dst from a BFS parent array, src first. Empty if dst is unreachable.
std::vector<unsigned> mesh_path(lab::span<const int> parent, unsigned src, unsigned dst);

// Disjoint-set union ("union-find").
class Dsu {
public:
	explicit Dsu(unsigned n);
	unsigned find(unsigned x);           // root of x's set, with path halving
	bool unite(unsigned a, unsigned b);  // true if two sets merged, false if already one
	unsigned set_size(unsigned x) { return size_[find(x)]; }
	unsigned parent_of(unsigned x) const { return parent_[x]; } // for the tests: no compression

private:
	std::vector<unsigned> parent_;
	std::vector<unsigned> size_; // valid for roots: number of nodes in the set
};

// Number of connected components of the mesh. d is filled in for the caller.
unsigned mesh_components(const Mesh &m, Dsu &d);

#endif
