use crate::{HList, HNode};

// TODO (Lab 3.2).
//
// hlist_add_head: the new node's next is the old head (Option::take() moves it out and
//   leaves None), then the head points to the new node.
// hlist_remove: walk with a cursor `let mut link = head;` (a &mut HList<T>): it is the
//   pointer that points to the current node, like the kernel's pprev. When the node under
//   it matches, take() it out of the link, put its `next` into the link, return its item.
//   Otherwise move on with `link = &mut node.next`.

/// Insert item at the front of the bucket.
pub fn hlist_add_head<T>(head: &mut HList<T>, item: T) {
    todo!("hlist_add_head")
}

/// Unlink the first node whose item matches, and return its item.
pub fn hlist_remove<T>(head: &mut HList<T>, mut matches: impl FnMut(&T) -> bool) -> Option<T> {
    todo!("hlist_remove")
}
