use crate::{BfsResult, Dsu, Mesh};

/// Hop counts and shortest-route parents from src.
pub fn mesh_bfs(m: &Mesh, src: u32) -> BfsResult {
    let n = m.size() as usize;
    let mut r = BfsResult { dist: vec![None; n], parent: vec![None; n], reached: 0 };
    let mut queue = Vec::with_capacity(n); // each node enters once, when first seen
    let mut head = 0;

    r.dist[src as usize] = Some(0);
    queue.push(src);
    while head < queue.len() {
        let v = queue[head];
        head += 1;
        let d = r.dist[v as usize].expect("queued nodes have a distance");
        for &w in m.neighbours(v) {
            if r.dist[w as usize].is_some() {
                continue; // already seen: at the same or a smaller distance
            }
            r.dist[w as usize] = Some(d + 1);
            r.parent[w as usize] = Some(v);
            queue.push(w);
        }
    }
    r.reached = queue.len() as u32;
    r
}

/// The route src, ..., dst from BFS parents; None if dst was not reached.
pub fn mesh_path(parent: &[Option<u32>], src: u32, dst: u32) -> Option<Vec<u32>> {
    let mut path = vec![dst];
    let mut v = dst;
    while v != src {
        v = parent[v as usize]?; // no parent before reaching src: unreachable
        path.push(v);
    }
    path.reverse(); // it was dst, ..., src
    Some(path)
}

impl Dsu {
    /// The root of x's set. Path halving: every node on the way skips a generation.
    pub fn find(&mut self, mut x: u32) -> u32 {
        while self.parent[x as usize] != x {
            let grandparent = self.parent[self.parent[x as usize] as usize];
            self.parent[x as usize] = grandparent;
            x = grandparent;
        }
        x
    }

    /// Merge the sets of a and b; false if they were already one.
    pub fn unite(&mut self, a: u32, b: u32) -> bool {
        let (mut ra, mut rb) = (self.find(a), self.find(b));
        if ra == rb {
            return false;
        }
        if self.size[ra as usize] < self.size[rb as usize] {
            std::mem::swap(&mut ra, &mut rb); // union by size: hang the smaller tree
        }
        self.parent[rb as usize] = ra;
        self.size[ra as usize] += self.size[rb as usize];
        true
    }
}

/// Number of connected groups, and the DSU that says which group each node is in.
pub fn mesh_components(m: &Mesh) -> (u32, Dsu) {
    let mut d = Dsu::new(m.size());
    let mut count = m.size();
    for v in 0..m.size() {
        for &w in m.neighbours(v) {
            if d.unite(v, w) {
                count -= 1;
            }
        }
    }
    (count, d)
}
