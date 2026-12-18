#include <algorithm>
#include <fstream>
#include <random>
#include <vector>

#include "check.h"
#include "mesh.hpp"

// path goes src -> dst over real links.
static bool valid_path(const Mesh &m, const std::vector<unsigned> &p, unsigned src, unsigned dst)
{
	if (p.empty() || p.front() != src || p.back() != dst)
		return false;
	for (std::size_t i = 0; i + 1 < p.size(); i++) {
		auto nb = m.neighbours(p[i]);

		if (std::find(nb.begin(), nb.end(), p[i + 1]) == nb.end())
			return false;
	}
	return true;
}

TEST(chain_distances)
{
	Mesh m(10);

	for (unsigned i = 0; i + 1 < 10; i++)
		m.link(i, i + 1);
	BfsResult r = mesh_bfs(m, 0);
	CHECK_EQ(r.reached, 10);
	for (int i = 0; i < 10; i++)
		CHECK_EQ(r.dist[i], i);
	CHECK_EQ(r.parent[0], -1);
	CHECK_EQ(r.parent[9], 8);
	auto p = mesh_path(r.parent, 0, 9);
	CHECK_EQ(p.size(), 10);
	CHECK(valid_path(m, p, 0, 9));
	CHECK_EQ(mesh_path(r.parent, 0, 0).size(), 1); // a route to yourself is one node
}

TEST(grid_is_manhattan_distance)
{
	constexpr unsigned w = 40;
	Mesh m(w * w);
	int bad = 0;

	for (unsigned y = 0; y < w; y++)
		for (unsigned x = 0; x < w; x++) {
			if (x + 1 < w)
				m.link(y * w + x, y * w + x + 1);
			if (y + 1 < w)
				m.link(y * w + x, (y + 1) * w + x);
		}
	BfsResult r = mesh_bfs(m, 0);
	CHECK_EQ(r.reached, w * w);
	for (unsigned v = 0; v < w * w; v++) {
		if (r.dist[v] != (int)(v % w + v / w))
			bad++;
		auto p = mesh_path(r.parent, 0, v);
		if ((int)p.size() != r.dist[v] + 1 || !valid_path(m, p, 0, v))
			bad++;
	}
	CHECK_EQ(bad, 0);
}

TEST(unreachable_nodes)
{
	Mesh m(6);
	Dsu d(0);

	m.link(0, 1);
	m.link(1, 2);
	m.link(3, 4); // 3-4 is an island, 5 is alone
	BfsResult r = mesh_bfs(m, 1);
	CHECK_EQ(r.reached, 3);
	CHECK(r.dist[3] == -1 && r.dist[4] == -1 && r.dist[5] == -1);
	CHECK(r.parent[4] == -1);
	CHECK(mesh_path(r.parent, 1, 4).empty());
	CHECK_EQ(mesh_components(m, d), 3);
}

// Random meshes: BFS distances against repeated relaxation (Bellman-Ford with weight 1).
TEST(random_meshes_match_relaxation)
{
	std::mt19937 rng(23);
	int bad = 0;

	for (int round = 0; round < 10 && !bad; round++) {
		unsigned n = 300 + rng() % 700, links = n * (1 + rng() % 3), src = rng() % n;
		Mesh m(n);
		std::vector<int> ref(n, -1);
		bool changed = true;

		for (unsigned e = 0; e < links; e++)
			m.link(rng() % n, rng() % n);
		ref[src] = 0;
		while (changed) {
			changed = false;
			for (unsigned v = 0; v < n; v++)
				for (unsigned w : m.neighbours(v))
					if (ref[w] >= 0 && (ref[v] < 0 || ref[w] + 1 < ref[v])) {
						ref[v] = ref[w] + 1;
						changed = true;
					}
		}
		BfsResult r = mesh_bfs(m, src);
		if (r.reached != (unsigned)std::count_if(ref.begin(), ref.end(), [](int x) { return x >= 0; }))
			bad++;
		for (unsigned v = 0; v < n; v++) {
			auto p = mesh_path(r.parent, src, v);

			if (r.dist[v] != ref[v])
				bad++;
			else if (ref[v] >= 0 && ((int)p.size() != ref[v] + 1 || !valid_path(m, p, src, v)))
				bad++;
		}
	}
	CHECK_EQ(bad, 0);
}

TEST(dsu_union_find)
{
	Dsu d(8);

	CHECK(d.unite(0, 1));
	CHECK(d.unite(2, 3));
	CHECK(!d.unite(1, 0)); // already together
	CHECK(d.unite(3, 1));
	CHECK_EQ(d.find(0), d.find(2));
	CHECK(d.find(4) != d.find(0));
	CHECK_EQ(d.set_size(3), 4);
	CHECK_EQ(d.set_size(7), 1);
}

// unite(i + 1, i) in order (the new node first): union by size keeps every node within
// log2(n) of its root.
TEST(dsu_stays_shallow)
{
	constexpr unsigned n = 4096;
	Dsu d(n);
	unsigned worst = 0;

	for (unsigned i = 0; i + 1 < n; i++)
		d.unite(i + 1, i);
	for (unsigned v = 0; v < n; v++) {
		unsigned depth = 0;

		for (unsigned x = v; d.parent_of(x) != x && depth < n; x = d.parent_of(x))
			depth++; // walk without compressing
		worst = std::max(worst, depth);
	}
	CHECK(worst <= 12); // log2(4096)
	CHECK_EQ(d.set_size(0), n);
}

TEST(components_match_bfs)
{
	std::mt19937 rng(29);
	int bad = 0;

	for (int round = 0; round < 10; round++) {
		unsigned n = 500 + rng() % 1000, comps = 0;
		Mesh m(n);
		Dsu d(0);
		std::vector<unsigned> ref(n);

		for (unsigned e = 0; e < n * 2 / 3; e++)
			m.link(rng() % n, rng() % n);
		// Model: label propagation until stable.
		for (unsigned v = 0; v < n; v++)
			ref[v] = v;
		for (bool changed = true; changed;) {
			changed = false;
			for (unsigned v = 0; v < n; v++)
				for (unsigned w : m.neighbours(v))
					if (ref[w] < ref[v]) {
						ref[v] = ref[w];
						changed = true;
					}
		}
		for (unsigned v = 0; v < n; v++)
			comps += ref[v] == v;
		if (mesh_components(m, d) != comps)
			bad++;
		for (unsigned v = 0; v < n; v++)
			if (d.find(v) != d.find(ref[v]))
				bad++;
	}
	CHECK_EQ(bad, 0);
}

TEST(sample_mesh_router_failure)
{
	std::ifstream f("../samples/home.mesh");
	Mesh m;
	Dsu d(0);

	CHECK(f.good());
	if (!f)
		return;
	m.load(f);
	CHECK_EQ(m.size(), 15);
	auto coord = m.find("coordinator"), stairs = m.find("router-stairs");
	auto attic = m.find("router-attic"), garage = m.find("temp-garage");
	CHECK(coord && stairs && attic && garage);
	if (!coord || !stairs || !attic || !garage)
		return;
	BfsResult r = mesh_bfs(m, *coord);
	CHECK_EQ(r.reached, 15);
	CHECK_EQ(r.dist[*garage], 5);
	CHECK_EQ(mesh_components(m, d), 1);
	m.isolate(*stairs); // the stairs router loses power
	r = mesh_bfs(m, *coord);
	CHECK_EQ(r.reached, 7);
	CHECK(r.dist[*attic] == -1 && r.dist[*garage] == -1);
	CHECK_EQ(mesh_components(m, d), 4); // main part, attic+garage, temp-bedroom, the dead router
}

int main()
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
