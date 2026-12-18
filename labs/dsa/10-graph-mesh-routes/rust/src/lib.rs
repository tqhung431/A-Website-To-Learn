//! Lab 5.2: routes in a mesh network. BFS for hop counts and routes, union-find (DSU) for
//! "which nodes can still talk to each other". The mesh itself is given.
//! You edit src/routes.rs: `mesh_bfs`, `mesh_path`, `Dsu::find`, `Dsu::unite`, `mesh_components`.

/// Neighbour table size per node, like the fixed tables of Zigbee or Thread routers.
pub const MESH_DEG: usize = 16;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum LinkError {
    Exists,
    Full,
    Invalid,
}

/// An undirected graph: neighbour lists of at most MESH_DEG nodes each.
#[derive(Default)]
pub struct Mesh {
    nbr: Vec<Vec<u32>>,
    names: Vec<String>,
}

impl Mesh {
    /// n nodes named "n0", "n1", ..., no links.
    pub fn new(n: u32) -> Self {
        Mesh { nbr: vec![Vec::new(); n as usize], names: (0..n).map(|i| format!("n{i}")).collect() }
    }

    /// Link a and b, both ways.
    pub fn link(&mut self, a: u32, b: u32) -> Result<(), LinkError> {
        let n = self.size();
        if a >= n || b >= n || a == b {
            return Err(LinkError::Invalid);
        }
        if self.nbr[a as usize].contains(&b) {
            return Err(LinkError::Exists);
        }
        if self.nbr[a as usize].len() == MESH_DEG || self.nbr[b as usize].len() == MESH_DEG {
            return Err(LinkError::Full);
        }
        self.nbr[a as usize].push(b);
        self.nbr[b as usize].push(a);
        Ok(())
    }

    /// Remove every link of v (the node failed).
    pub fn isolate(&mut self, v: u32) {
        for w in std::mem::take(&mut self.nbr[v as usize]) {
            self.nbr[w as usize].retain(|&x| x != v);
        }
    }

    /// Lines "nameA nameB"; '#' starts a comment line. Replaces the mesh.
    pub fn load(&mut self, text: &str) {
        *self = Mesh::default();
        for line in text.lines().filter(|l| !l.starts_with('#')) {
            let mut it = line.split_whitespace();
            if let (Some(a), Some(b)) = (it.next(), it.next()) {
                let (x, y) = (self.node(a), self.node(b));
                let _ = self.link(x, y);
            }
        }
    }

    fn node(&mut self, name: &str) -> u32 {
        if let Some(i) = self.find(name) {
            return i;
        }
        self.names.push(name.to_string());
        self.nbr.push(Vec::new());
        self.size() - 1
    }

    pub fn find(&self, name: &str) -> Option<u32> {
        self.names.iter().position(|n| n == name).map(|i| i as u32)
    }

    pub fn size(&self) -> u32 {
        self.nbr.len() as u32
    }

    pub fn neighbours(&self, v: u32) -> &[u32] {
        &self.nbr[v as usize]
    }
}

pub struct BfsResult {
    pub dist: Vec<Option<u32>>,   // hop count from src; None if unreachable
    pub parent: Vec<Option<u32>>, // previous node on a shortest route; None for src and unreachable
    pub reached: u32,             // number of reachable nodes, src included
}

/// Union-find with union by size and path halving.
pub struct Dsu {
    parent: Vec<u32>,
    size: Vec<u32>, // valid for roots: number of nodes in the set
}

impl Dsu {
    /// n singleton sets.
    pub fn new(n: u32) -> Self {
        Dsu { parent: (0..n).collect(), size: vec![1; n as usize] }
    }

    pub fn set_size(&mut self, x: u32) -> u32 {
        let r = self.find(x);
        self.size[r as usize]
    }

    /// For the tests: the parent link, without compressing anything.
    pub fn parent_of(&self, x: u32) -> u32 {
        self.parent[x as usize]
    }
}

#[cfg(not(feature = "sol"))]
#[allow(unused_variables, unused_imports, unused_mut, dead_code)]
mod routes;
#[cfg(feature = "sol")]
#[path = "../solution/routes.rs"]
mod routes;

pub use routes::{mesh_bfs, mesh_components, mesh_path};
