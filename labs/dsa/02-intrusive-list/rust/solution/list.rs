use crate::{ListArena, NIL};

impl ListArena {
    /// An empty list: next and prev point to the node itself.
    pub fn init(&mut self, h: usize) {
        self.links[h].next = h;
        self.links[h].prev = h;
    }

    pub fn is_empty(&self, h: usize) -> bool {
        self.links[h].next == h
    }

    /// The four writes: put n between two nodes that are next to each other.
    fn insert_between(&mut self, n: usize, prev: usize, next: usize) {
        self.links[next].prev = n;
        self.links[n].next = next;
        self.links[n].prev = prev;
        self.links[prev].next = n;
    }

    /// Insert n right after h: at the front (stack order, LIFO).
    pub fn add(&mut self, n: usize, h: usize) {
        let next = self.links[h].next;
        self.insert_between(n, h, next);
    }

    /// Insert n right before h, i.e. at the end (queue order, FIFO).
    pub fn add_tail(&mut self, n: usize, h: usize) {
        let prev = self.links[h].prev;
        self.insert_between(n, prev, h);
    }

    /// Unlink n: join its neighbours, then poison n's links.
    pub fn del(&mut self, n: usize) {
        let crate::Link { next, prev } = self.links[n];
        self.links[next].prev = prev;
        self.links[prev].next = next;
        self.links[n] = crate::Link { next: NIL, prev: NIL };
    }
}
