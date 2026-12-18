#include <algorithm>

#include "mesh.hpp"

BfsResult mesh_bfs(const Mesh &m, unsigned src)
{
	BfsResult r{ std::vector<int>(m.size(), -1), std::vector<int>(m.size(), -1), 0 };
	std::vector<unsigned> queue; // each node enters once (when first seen): FIFO by index
	std::size_t head = 0;

	queue.reserve(m.size());
	r.dist[src] = 0;
	queue.push_back(src);
	while (head < queue.size()) {
		unsigned v = queue[head++];

		for (unsigned w : m.neighbours(v)) {
			if (r.dist[w] >= 0)
				continue; // already seen: at the same or a smaller distance
			r.dist[w] = r.dist[v] + 1;
			r.parent[w] = (int)v;
			queue.push_back(w);
		}
	}
	r.reached = (unsigned)queue.size();
	return r;
}

std::vector<unsigned> mesh_path(std::span<const int> parent, unsigned src, unsigned dst)
{
	std::vector<unsigned> path;

	if (dst != src && parent[dst] < 0)
		return path;
	for (int v = (int)dst; v >= 0; v = parent[v]) { // dst, ..., src: backwards
		path.push_back((unsigned)v);
		if ((unsigned)v == src)
			break;
	}
	std::reverse(path.begin(), path.end());
	return path;
}

Dsu::Dsu(unsigned n) : parent_(n), size_(n, 1)
{
	for (unsigned i = 0; i < n; i++)
		parent_[i] = i;
}

unsigned Dsu::find(unsigned x)
{
	while (parent_[x] != x) {
		parent_[x] = parent_[parent_[x]]; // path halving: skip a generation
		x = parent_[x];
	}
	return x;
}

bool Dsu::unite(unsigned a, unsigned b)
{
	unsigned ra = find(a), rb = find(b);

	if (ra == rb)
		return false;
	if (size_[ra] < size_[rb]) // union by size: hang the smaller tree
		std::swap(ra, rb);
	parent_[rb] = ra;
	size_[ra] += size_[rb];
	return true;
}

unsigned mesh_components(const Mesh &m, Dsu &d)
{
	unsigned count = m.size();

	d = Dsu(m.size());
	for (unsigned v = 0; v < m.size(); v++)
		for (unsigned w : m.neighbours(v))
			count -= d.unite(v, w) ? 1 : 0;
	return count;
}
