//! Lab 5.1: BitBake-style task ordering. A directed graph in CSR form (given), Kahn's
//! topological sort and a three-colour DFS that reports a dependency loop.
//! You edit src/toposort.rs: `toposort` and `find_cycle`.

use std::collections::HashMap;

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct Edge {
    pub from: u32, // `from` runs before `to`
    pub to: u32,
}

/// Nodes are numbered 0.. in the order their names are first seen.
#[derive(Default)]
pub struct Graph {
    names: Vec<String>,
    index: HashMap<String, u32>,
    edges: Vec<Edge>,
    off: Vec<usize>, // CSR: the successors of v are adj[off[v]..off[v + 1]]
    adj: Vec<u32>,
}

impl Graph {
    pub fn new() -> Self {
        Self::default()
    }

    /// Index of `name`; added if new.
    pub fn node(&mut self, name: &str) -> u32 {
        if let Some(&v) = self.index.get(name) {
            return v;
        }
        let v = self.names.len() as u32;
        self.names.push(name.to_string());
        self.index.insert(name.to_string(), v);
        v
    }

    /// before -> after. Call finish() after the last edge.
    pub fn edge(&mut self, before: u32, after: u32) {
        self.edges.push(Edge { from: before, to: after });
    }

    /// Build the CSR arrays: a counting sort of the edges by source, O(n + m).
    pub fn finish(&mut self) {
        let n = self.size();
        self.off = vec![0; n + 1];
        for e in &self.edges {
            self.off[e.from as usize + 1] += 1;
        }
        for v in 0..n {
            self.off[v + 1] += self.off[v];
        }
        let mut pos = self.off[..n].to_vec();
        self.adj = vec![0; self.edges.len()];
        for e in &self.edges {
            self.adj[pos[e.from as usize]] = e.to;
            pos[e.from as usize] += 1;
        }
    }

    /// Lines "task: dep dep ..." (each dep runs before task); '#' starts a comment line.
    pub fn load(&mut self, text: &str) {
        for line in text.lines() {
            let Some((left, right)) = line.split_once(':') else { continue };
            if line.starts_with('#') {
                continue;
            }
            let Some(task) = left.split_whitespace().next() else { continue };
            let t = self.node(task);
            for dep in right.split_whitespace() {
                let d = self.node(dep);
                self.edge(d, t);
            }
        }
        self.finish();
    }

    pub fn size(&self) -> usize {
        self.names.len()
    }

    pub fn name(&self, v: u32) -> &str {
        &self.names[v as usize]
    }

    /// In the order they were added.
    pub fn edges(&self) -> &[Edge] {
        &self.edges
    }

    /// The nodes w with an edge v -> w.
    pub fn out(&self, v: u32) -> &[u32] {
        &self.adj[self.off[v as usize]..self.off[v as usize + 1]]
    }
}

#[cfg(not(feature = "sol"))]
#[allow(unused_variables, unused_imports, unused_mut, dead_code)]
mod toposort;
#[cfg(feature = "sol")]
#[path = "../solution/toposort.rs"]
mod toposort;

pub use toposort::{find_cycle, toposort};
