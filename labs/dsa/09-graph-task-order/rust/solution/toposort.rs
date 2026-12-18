use crate::Graph;

/// Kahn's algorithm. Nodes with no inputs start in index order, then in the order they
/// become ready. Shorter than g.size() means there is a cycle.
pub fn toposort(g: &Graph) -> Vec<u32> {
    let mut indeg = vec![0u32; g.size()];
    for e in g.edges() {
        indeg[e.to as usize] += 1;
    }
    // `order` doubles as the FIFO queue: order[head..] is waiting.
    let mut order: Vec<u32> = (0..g.size() as u32).filter(|&v| indeg[v as usize] == 0).collect();
    let mut head = 0;
    while head < order.len() {
        let v = order[head];
        head += 1;
        for &w in g.out(v) {
            indeg[w as usize] -= 1;
            if indeg[w as usize] == 0 {
                order.push(w);
            }
        }
    }
    order
}

#[derive(Clone, Copy, PartialEq)]
enum Color {
    White, // not visited
    Gray,  // on the current DFS path
    Black, // finished: no cycle through it
}

struct Dfs<'g> {
    g: &'g Graph,
    color: Vec<Color>,
    parent: Vec<u32>,
}

impl Dfs<'_> {
    /// The node that closes a cycle, if one is reachable from v.
    fn visit(&mut self, v: u32) -> Option<u32> {
        self.color[v as usize] = Color::Gray;
        for &w in self.g.out(v) {
            match self.color[w as usize] {
                Color::Gray => {
                    // back edge v -> w: w ... v -> w is a cycle
                    self.parent[w as usize] = v;
                    return Some(w);
                }
                Color::White => {
                    self.parent[w as usize] = v;
                    if let Some(c) = self.visit(w) {
                        return Some(c);
                    }
                }
                Color::Black => {}
            }
        }
        self.color[v as usize] = Color::Black;
        None
    }
}

/// The nodes of one cycle in edge order (each has an edge to the next, the last to the
/// first), or empty if the graph has none.
pub fn find_cycle(g: &Graph) -> Vec<u32> {
    let mut d = Dfs { g, color: vec![Color::White; g.size()], parent: vec![0; g.size()] };
    for s in 0..g.size() as u32 {
        if d.color[s as usize] != Color::White {
            continue;
        }
        if let Some(w) = d.visit(s) {
            // Walk parent links back from the node that closed the cycle until w.
            let mut cycle = vec![d.parent[w as usize]];
            while *cycle.last().unwrap() != w {
                cycle.push(d.parent[*cycle.last().unwrap() as usize]);
            }
            cycle.reverse(); // it was backwards (w last)
            return cycle;
        }
    }
    Vec::new()
}
