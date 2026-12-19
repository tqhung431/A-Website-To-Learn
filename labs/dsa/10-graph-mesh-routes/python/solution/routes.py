"""Lab 5.2: BFS for hop counts and routes, union-find (DSU) for "which nodes can still
talk to each other". Reference solution."""
from dataclasses import dataclass


@dataclass
class BfsResult:
    dist: list  # hop count from src; None if unreachable
    parent: list  # previous node on a shortest route; None for src and unreachable nodes
    reached: int  # number of reachable nodes, src included


class Dsu:
    """Union-find with union by size and path halving."""

    def __init__(self, n):
        self.parent = list(range(n))  # n singleton sets
        self.size = [1] * n  # valid for roots: number of nodes in the set

    def set_size(self, x):
        return self.size[self.find(x)]

    def parent_of(self, x):
        """For the tests: the parent link, without compressing anything."""
        return self.parent[x]

    def find(self, x):
        p = self.parent
        while p[x] != x:
            p[x] = p[p[x]]  # path halving: skip a generation
            x = p[x]
        return x

    def unite(self, a, b):
        ra, rb = self.find(a), self.find(b)
        if ra == rb:
            return False
        if self.size[ra] < self.size[rb]:
            ra, rb = rb, ra  # union by size: hang the smaller tree
        self.parent[rb] = ra
        self.size[ra] += self.size[rb]
        return True


def mesh_bfs(m, src):
    n = len(m)
    r = BfsResult([None] * n, [None] * n, 0)
    r.dist[src] = 0
    queue, head = [src], 0  # each node enters once, when first seen
    while head < len(queue):
        v = queue[head]
        head += 1
        for w in m.neighbours(v):
            if r.dist[w] is None:
                r.dist[w] = r.dist[v] + 1
                r.parent[w] = v
                queue.append(w)
    r.reached = len(queue)
    return r


def mesh_path(parent, src, dst):
    path = [dst]
    while path[-1] != src:
        p = parent[path[-1]]
        if p is None:
            return None  # no parent before reaching src: unreachable
        path.append(p)
    path.reverse()  # it was dst, ..., src
    return path


def mesh_components(m):
    d = Dsu(len(m))
    count = len(m)
    for v in range(len(m)):
        for w in m.neighbours(v):
            if d.unite(v, w):
                count -= 1
    return count, d
