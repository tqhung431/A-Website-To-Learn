use crate::{BfsResult, Dsu, Mesh};

// TODO (Lab 5.2).
//
// mesh_bfs: dist[src] = Some(0); a FIFO queue (a Vec plus a head index is enough: every node
//   enters once). For each neighbour w of v not seen yet: dist = dist[v] + 1, parent = v,
//   enqueue. reached = number of nodes that entered the queue.
// mesh_path: follow parent links from dst back to src (None as soon as a link is missing:
//   the `?` operator does that), then reverse. A route to yourself is [src].
// Dsu::find: path halving, parent[x] = parent[parent[x]] while walking up.
// Dsu::unite: find both roots; hang the smaller set under the larger, add the sizes.
// mesh_components: start from n singletons; every successful unite merges two groups.

/// Hop counts and shortest-route parents from src.
pub fn mesh_bfs(m: &Mesh, src: u32) -> BfsResult {
    todo!("mesh_bfs")
}

/// The route src, ..., dst from BFS parents; None if dst was not reached.
pub fn mesh_path(parent: &[Option<u32>], src: u32, dst: u32) -> Option<Vec<u32>> {
    todo!("mesh_path")
}

impl Dsu {
    /// The root of x's set. Path halving: every node on the way skips a generation.
    pub fn find(&mut self, x: u32) -> u32 {
        todo!("find")
    }

    /// Merge the sets of a and b; false if they were already one.
    pub fn unite(&mut self, a: u32, b: u32) -> bool {
        todo!("unite")
    }
}

/// Number of connected groups, and the DSU that says which group each node is in.
pub fn mesh_components(m: &Mesh) -> (u32, Dsu) {
    todo!("mesh_components")
}
