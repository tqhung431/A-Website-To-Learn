"""Lab 5.2: BFS for hop counts and routes, union-find (DSU) for "which nodes can still
talk to each other"."""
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

    # TODO (Lab 5.2).
    # find(x):     follow parent links to the root. Path halving: on the way, point every
    #              node at its grandparent (parent[x] = parent[parent[x]]). No recursion.
    # unite(a, b): roots ra, rb; False if equal. Hang the root of the SMALLER set under the
    #              other one (union by size) and add the sizes. True.

    def find(self, x):
        raise NotImplementedError("find")

    def unite(self, a, b):
        raise NotImplementedError("unite")


# TODO (Lab 5.2).
#
# mesh_bfs(m, src): dist[src] = 0; a FIFO queue (a list plus a head index, or
#   collections.deque). For each neighbour w of v not seen yet: dist[w] = dist[v] + 1,
#   parent[w] = v, queue it. A node is marked when QUEUED, not when taken, so it enters
#   the queue once. reached = how many nodes were queued.
# mesh_path(parent, src, dst): walk parent links from dst back to src, then reverse.
#   None if a link is missing before src (dst unreachable). mesh_path(p, s, s) == [s].
# mesh_components(m): a Dsu of len(m) nodes; unite the two ends of every link. The count
#   starts at len(m) and drops by one for every unite() that merged two sets.
#   Return (count, dsu).


def mesh_bfs(m, src):
    raise NotImplementedError("mesh_bfs")


def mesh_path(parent, src, dst):
    raise NotImplementedError("mesh_path")


def mesh_components(m):
    raise NotImplementedError("mesh_components")
