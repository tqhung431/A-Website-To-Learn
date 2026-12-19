"""Lab 5.1: Kahn's topological sort and a three-colour DFS that reports a loop."""

# TODO (Lab 5.1).
#
# toposort(g): Kahn. indeg[v] = number of edges into v (one pass over g.edges). Start
#   with every node of in-degree 0 in index order; take nodes FIFO, and for each
#   successor w of v decrement indeg[w], appending w when it reaches 0. The result list
#   can be the queue itself (keep a head index). Fewer than len(g) nodes: a cycle.
# find_cycle(g): DFS with three colours: WHITE = not visited, GRAY = on the current path,
#   BLACK = finished. An edge v -> w with w GRAY closes a cycle w .. v -> w: record
#   parent[w] = v, then walk parent links from v back to w and reverse. Try every WHITE
#   start node in index order. Return [] if there is no cycle.
#   Python stops recursion at about 1000 levels and a dependency chain can be longer:
#   keep your own stack of (node, next successor position) instead of recursing.


def toposort(g):
    """The nodes in an order where every edge points forward; shorter than len(g) if the
    graph has a cycle."""
    raise NotImplementedError("toposort")


def find_cycle(g):
    """The nodes of one cycle in edge order (each has an edge to the next, the last to the
    first), or [] if the graph has none."""
    raise NotImplementedError("find_cycle")
