use dsa_graph_task_order::{find_cycle, toposort, Graph};
use labtest::Rng;

/// "a>b b>c x ..." : edges, or a lone node.
fn build(spec: &str) -> Graph {
    let mut g = Graph::new();
    for tok in spec.split_whitespace() {
        match tok.split_once('>') {
            None => {
                g.node(tok);
            }
            Some((a, b)) => {
                let (a, b) = (g.node(a), g.node(b));
                g.edge(a, b);
            }
        }
    }
    g.finish();
    g
}

/// Every node exactly once, and every edge pointing forward.
fn valid_order(g: &Graph, order: &[u32]) -> bool {
    let n = g.size();
    let mut pos = vec![usize::MAX; n];
    if order.len() != n {
        return false;
    }
    for (i, &v) in order.iter().enumerate() {
        if v as usize >= n || pos[v as usize] != usize::MAX {
            return false;
        }
        pos[v as usize] = i;
    }
    g.edges().iter().all(|e| pos[e.from as usize] < pos[e.to as usize])
}

/// Distinct nodes, each with an edge to the next and the last back to the first.
fn valid_cycle(g: &Graph, c: &[u32]) -> bool {
    !c.is_empty()
        && c.len() <= g.size()
        && c.iter().enumerate().all(|(i, &v)| {
            c.iter().filter(|&&x| x == v).count() == 1 && g.out(v).contains(&c[(i + 1) % c.len()])
        })
}

#[test]
fn chain_and_diamond() {
    let g = build("fetch>unpack unpack>patch patch>configure configure>compile");
    assert!(valid_order(&g, &toposort(&g)));
    let g = build("d c b a a>b a>c b>d c>d"); // d c b a: indexes 0..3, edges form a diamond
    assert!(valid_order(&g, &toposort(&g)));
    assert!(find_cycle(&g).is_empty());
}

#[test]
fn ties_come_out_in_index_order() {
    // No edges at all, then a fan-out: the FIFO order is fully determined.
    let g = build("n0 n1 n2 n3 n4 n0>n4 n0>n3");
    assert_eq!(toposort(&g), [0, 1, 2, 4, 3]);
}

#[test]
fn cycle_is_reported() {
    let g = build("a>b b>c c>d d>b x>a d>y");
    assert!(toposort(&g).len() < g.size());
    let c = find_cycle(&g);
    assert_eq!(c.len(), 3); // b -> c -> d -> b; a, x, y are not on it
    assert!(valid_cycle(&g, &c));
}

#[test]
fn self_loop() {
    let g = build("a>b b>b");
    assert!(toposort(&g).len() < g.size());
    assert_eq!(find_cycle(&g), [1]);
}

#[test]
fn sample_image_tasks() {
    let mut g = Graph::new();
    g.load(&std::fs::read_to_string("../samples/image.tasks").unwrap());
    assert_eq!(g.size(), 35);
    let order = toposort(&g);
    assert!(valid_order(&g, &order));
    let at = |name: &str| order.iter().position(|&v| g.name(v) == name).unwrap();
    assert_eq!(at("zlib.do_fetch"), 0);
    assert!(at("zlib.do_install") < at("openssl.do_configure"));
    assert_eq!(at("core-image-mylab.do_rootfs"), 32); // only do_image and do_image_complete come after it
}

#[test]
fn sample_loop_is_found() {
    let mut g = Graph::new();
    g.load(&std::fs::read_to_string("../samples/loop.tasks").unwrap());
    assert!(toposort(&g).len() < g.size());
    assert!(valid_cycle(&g, &find_cycle(&g)));
}

/// Random DAGs (edges from lower to higher hidden rank), then one back edge added.
#[test]
fn random_graphs() {
    let mut rng = Rng::new(17);
    for _ in 0..20 {
        let n = 200 + rng.below(1500) as u32;
        let mut g = Graph::new();
        for i in 0..n {
            g.node(&format!("t{i}"));
        }
        let mut rank: Vec<u32> = (0..n).collect();
        for i in (1..rank.len()).rev() {
            rank.swap(i, rng.below(i as u64 + 1) as usize); // hide the order
        }
        for _ in 0..n * 4 {
            let (a, b) = (rng.below(n as u64) as u32, rng.below(n as u64) as u32);
            if rank[a as usize] < rank[b as usize] {
                g.edge(a, b);
            } else if rank[a as usize] > rank[b as usize] {
                g.edge(b, a);
            }
        }
        g.finish();
        let order = toposort(&g);
        assert!(valid_order(&g, &order));
        assert!(find_cycle(&g).is_empty());
        // Close a cycle: add an existing edge a -> b backwards.
        let e = g.edges()[rng.below(g.edges().len() as u64) as usize];
        g.edge(e.to, e.from);
        g.finish();
        assert!(toposort(&g).len() < n as usize);
        assert!(valid_cycle(&g, &find_cycle(&g)));
    }
}
