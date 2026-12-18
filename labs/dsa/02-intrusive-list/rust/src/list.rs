use crate::{ListArena, NIL};

// TODO (Lab 1.2). self.links[i].next / .prev are the two links of node i.
//
// Every insertion puts n between two neighbours prev and next with four writes:
//     links[next].prev = n;   links[n].next = next;
//     links[n].prev = prev;   links[prev].next = n;
// add(n, h):      between h and links[h].next  (front: stack, LIFO)
// add_tail(n, h): between links[h].prev and h  (end: queue, FIFO; the last node is h.prev)
// del(n):         join n's neighbours to each other, then set both links of n to NIL.

impl ListArena {
    /// An empty list: next and prev point to the node itself.
    pub fn init(&mut self, h: usize) {
        todo!("init")
    }

    pub fn is_empty(&self, h: usize) -> bool {
        todo!("is_empty")
    }

    /// Insert n right after h: at the front (stack order, LIFO).
    pub fn add(&mut self, n: usize, h: usize) {
        todo!("add")
    }

    /// Insert n right before h, i.e. at the end (queue order, FIFO).
    pub fn add_tail(&mut self, n: usize, h: usize) {
        todo!("add_tail")
    }

    /// Unlink n: join its neighbours, then poison n's links.
    pub fn del(&mut self, n: usize) {
        todo!("del")
    }
}
