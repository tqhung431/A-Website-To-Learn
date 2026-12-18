#include <algorithm>

#include "mesh.hpp"

// TODO (Lab 5.2).
//
// mesh_bfs: dist and parent start at -1 (given below), then dist[src] = 0 and src goes on a
//   FIFO queue (a std::vector plus a `head` index is enough). Pop v; for each neighbour w
//   with dist[w] == -1: dist[w] = dist[v] + 1, parent[w] = v, push w. Mark w when you PUSH
//   it, not when you pop it, or nodes enter the queue many times.
// mesh_path: follow parent from dst back to src, then std::reverse.
//
// Dsu::find: while parent_[x] != x: parent_[x] = parent_[parent_[x]]; x = parent_[x];
// Dsu::unite: find both roots; if equal return false; otherwise hang the root of the
//   SMALLER set under the other one, add the sizes, return true.
// mesh_components: d = Dsu(m.size()); start with m.size() components; every successful
//   unite removes one.

BfsResult mesh_bfs(const Mesh &m, unsigned src)
{
	BfsResult r{ std::vector<int>(m.size(), -1), std::vector<int>(m.size(), -1), 0 };

	(void)src;
	return r;
}

std::vector<unsigned> mesh_path(std::span<const int> parent, unsigned src, unsigned dst)
{
	(void)parent;
	(void)src;
	(void)dst;
	return {};
}

Dsu::Dsu(unsigned n) : parent_(n), size_(n, 1)
{
	for (unsigned i = 0; i < n; i++)
		parent_[i] = i;
}

unsigned Dsu::find(unsigned x)
{
	return x;
}

bool Dsu::unite(unsigned a, unsigned b)
{
	(void)a;
	(void)b;
	return false;
}

unsigned mesh_components(const Mesh &m, Dsu &d)
{
	d = Dsu(m.size());
	return 0;
}
