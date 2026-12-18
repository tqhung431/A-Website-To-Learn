use crate::{HList, HNode};

/// Insert item at the front of the bucket.
pub fn hlist_add_head<T>(head: &mut HList<T>, item: T) {
    let next = head.take(); // the old first node, if any
    *head = Some(Box::new(HNode { item, next }));
}

/// Unlink the first node whose item matches, and return its item.
pub fn hlist_remove<T>(head: &mut HList<T>, mut matches: impl FnMut(&T) -> bool) -> Option<T> {
    // `link` is the pointer that points to the current node: first the bucket head, then a
    // node's `next`. Same role as the kernel's pprev, so the first node is not a special case.
    let mut link = head;
    loop {
        match link {
            None => return None,
            Some(node) if matches(&node.item) => {
                let node = link.take().expect("just matched Some");
                *link = node.next; // whoever pointed at the node now points past it
                return Some(node.item);
            }
            Some(node) => link = &mut node.next,
        }
    }
}
