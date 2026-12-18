use crate::Graph;

// TODO (Lab 5.1).
//
// toposort (Kahn): count in-degrees over g.edges(); start with every node of in-degree 0 in
//   index order; take nodes in FIFO order, and for each w in g.out(v) decrement indeg[w],
//   adding w when it reaches 0. Tip: the result Vec can double as the queue (a `head` index).
//
// find_cycle (DFS with three colours): White = not visited, Gray = on the current path,
//   Black = finished. Reaching a Gray node w from v is a back edge: w ... v -> w is a
//   cycle. Record parent[w] = v for every edge you follow (and for the back edge), then
//   walk parent links from parent[w] back to w and reverse. Try every White start node.

/// Kahn's algorithm. Nodes with no inputs start in index order, then in the order they
/// become ready. Shorter than g.size() means there is a cycle.
pub fn toposort(g: &Graph) -> Vec<u32> {
    todo!("toposort")
}

/// The nodes of one cycle in edge order (each has an edge to the next, the last to the
/// first), or empty if the graph has none.
pub fn find_cycle(g: &Graph) -> Vec<u32> {
    todo!("find_cycle")
}
