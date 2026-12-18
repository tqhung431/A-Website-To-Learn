use dsa_graph_mesh_routes::{mesh_bfs, mesh_components, mesh_path, Dsu, Mesh};
use labtest::Rng;

/// The path goes src -> dst over real links.
fn valid_path(m: &Mesh, p: &[u32], src: u32, dst: u32) -> bool {
    p.first() == Some(&src) && p.last() == Some(&dst) && p.windows(2).all(|w| m.neighbours(w[0]).contains(&w[1]))
}

#[test]
fn chain_distances() {
    let mut m = Mesh::new(10);
    for i in 0..9 {
        m.link(i, i + 1).unwrap();
    }
    let r = mesh_bfs(&m, 0);
    assert_eq!(r.reached, 10);
    assert_eq!(r.dist, (0..10).map(Some).collect::<Vec<_>>());
    assert_eq!((r.parent[0], r.parent[9]), (None, Some(8)));
    let p = mesh_path(&r.parent, 0, 9).unwrap();
    assert_eq!(p.len(), 10);
    assert!(valid_path(&m, &p, 0, 9));
    assert_eq!(mesh_path(&r.parent, 0, 0), Some(vec![0])); // a route to yourself is one node
}

#[test]
fn grid_is_manhattan_distance() {
    const W: u32 = 40;
    let mut m = Mesh::new(W * W);
    for y in 0..W {
        for x in 0..W {
            if x + 1 < W {
                m.link(y * W + x, y * W + x + 1).unwrap();
            }
            if y + 1 < W {
                m.link(y * W + x, (y + 1) * W + x).unwrap();
            }
        }
    }
    let r = mesh_bfs(&m, 0);
    assert_eq!(r.reached, W * W);
    for v in 0..W * W {
        assert_eq!(r.dist[v as usize], Some(v % W + v / W));
        let p = mesh_path(&r.parent, 0, v).unwrap();
        assert!(p.len() as u32 == v % W + v / W + 1 && valid_path(&m, &p, 0, v));
    }
}

#[test]
fn unreachable_nodes() {
    let mut m = Mesh::new(6);
    m.link(0, 1).unwrap();
    m.link(1, 2).unwrap();
    m.link(3, 4).unwrap(); // 3-4 is an island, 5 is alone
    let r = mesh_bfs(&m, 1);
    assert_eq!(r.reached, 3);
    assert_eq!(&r.dist[3..], [None, None, None]);
    assert_eq!(r.parent[4], None);
    assert_eq!(mesh_path(&r.parent, 1, 4), None);
    assert_eq!(mesh_components(&m).0, 3);
}

/// Random meshes: BFS distances against repeated relaxation (Bellman-Ford with weight 1).
#[test]
fn random_meshes_match_relaxation() {
    let mut rng = Rng::new(23);
    for _ in 0..10 {
        let n = 300 + rng.below(700) as u32;
        let mut m = Mesh::new(n);
        for _ in 0..n * (1 + rng.below(3) as u32) {
            let _ = m.link(rng.below(n as u64) as u32, rng.below(n as u64) as u32);
        }
        let src = rng.below(n as u64) as u32;
        let mut reference: Vec<Option<u32>> = vec![None; n as usize];
        reference[src as usize] = Some(0);
        let mut changed = true;
        while changed {
            changed = false;
            for v in 0..n {
                for &w in m.neighbours(v) {
                    if let Some(dw) = reference[w as usize] {
                        if reference[v as usize].is_none_or(|dv| dw + 1 < dv) {
                            reference[v as usize] = Some(dw + 1);
                            changed = true;
                        }
                    }
                }
            }
        }
        let r = mesh_bfs(&m, src);
        assert_eq!(r.reached as usize, reference.iter().flatten().count());
        assert_eq!(r.dist, reference);
        for v in 0..n {
            if let Some(d) = reference[v as usize] {
                let p = mesh_path(&r.parent, src, v).unwrap();
                assert!(p.len() as u32 == d + 1 && valid_path(&m, &p, src, v));
            }
        }
    }
}

#[test]
fn dsu_union_find() {
    let mut d = Dsu::new(8);
    assert!(d.unite(0, 1));
    assert!(d.unite(2, 3));
    assert!(!d.unite(1, 0)); // already together
    assert!(d.unite(3, 1));
    assert_eq!(d.find(0), d.find(2));
    assert_ne!(d.find(4), d.find(0));
    assert_eq!(d.set_size(3), 4);
    assert_eq!(d.set_size(7), 1);
}

/// unite(i + 1, i) in order (the new node first): union by size keeps every node within
/// log2(n) of its root.
#[test]
fn dsu_stays_shallow() {
    const N: u32 = 4096;
    let mut d = Dsu::new(N);
    for i in 0..N - 1 {
        d.unite(i + 1, i);
    }
    let depth = |mut x: u32| {
        let mut k = 0;
        while d.parent_of(x) != x && k < N {
            x = d.parent_of(x); // walk without compressing
            k += 1;
        }
        k
    };
    let worst = (0..N).map(depth).max().unwrap();
    assert!(worst <= 12, "depth {worst}"); // log2(4096)
    assert_eq!(d.set_size(0), N);
}

#[test]
fn components_match_label_propagation() {
    let mut rng = Rng::new(29);
    for _ in 0..10 {
        let n = 500 + rng.below(1000) as u32;
        let mut m = Mesh::new(n);
        for _ in 0..n * 2 / 3 {
            let _ = m.link(rng.below(n as u64) as u32, rng.below(n as u64) as u32);
        }
        // Model: label propagation until stable.
        let mut label: Vec<u32> = (0..n).collect();
        let mut changed = true;
        while changed {
            changed = false;
            for v in 0..n {
                for &w in m.neighbours(v) {
                    if label[w as usize] < label[v as usize] {
                        label[v as usize] = label[w as usize];
                        changed = true;
                    }
                }
            }
        }
        let comps = (0..n).filter(|&v| label[v as usize] == v).count() as u32;
        let (count, mut d) = mesh_components(&m);
        assert_eq!(count, comps);
        for v in 0..n {
            assert_eq!(d.find(v), d.find(label[v as usize]));
        }
    }
}

#[test]
fn sample_mesh_router_failure() {
    let mut m = Mesh::default();
    m.load(&std::fs::read_to_string("../samples/home.mesh").unwrap());
    assert_eq!(m.size(), 15);
    let id = |name| m.find(name).unwrap();
    let (coord, stairs, attic, garage) = (id("coordinator"), id("router-stairs"), id("router-attic"), id("temp-garage"));
    let r = mesh_bfs(&m, coord);
    assert_eq!(r.reached, 15);
    assert_eq!(r.dist[garage as usize], Some(5));
    assert_eq!(mesh_components(&m).0, 1);
    m.isolate(stairs); // the stairs router loses power
    let r = mesh_bfs(&m, coord);
    assert_eq!(r.reached, 7);
    assert_eq!((r.dist[attic as usize], r.dist[garage as usize]), (None, None));
    assert_eq!(mesh_components(&m).0, 4); // main part, attic+garage, temp-bedroom, the dead router
}
