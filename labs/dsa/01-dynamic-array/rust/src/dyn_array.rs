use crate::VecError;

pub struct DynArray<T> {
    slots: Box<[Option<T>]>, // capacity() slots; slots[..len] are Some
    len: usize,
    reallocs: usize, // how many times the buffer was (re)allocated
}

impl<T> Default for DynArray<T> {
    fn default() -> Self {
        Self::new()
    }
}

impl<T> DynArray<T> {
    // ---- given ----

    pub fn new() -> Self {
        DynArray { slots: Box::new([]), len: 0, reallocs: 0 }
    }

    pub fn len(&self) -> usize {
        self.len
    }

    pub fn is_empty(&self) -> bool {
        self.len == 0
    }

    pub fn capacity(&self) -> usize {
        self.slots.len()
    }

    pub fn reallocs(&self) -> usize {
        self.reallocs
    }

    /// Largest capacity whose buffer still fits in `isize::MAX` bytes.
    pub fn max_capacity() -> usize {
        isize::MAX as usize / std::mem::size_of::<Option<T>>().max(1)
    }

    pub fn get(&self, i: usize) -> Option<&T> {
        if i < self.len {
            self.slots[i].as_ref()
        } else {
            None
        }
    }

    fn grow(&mut self) -> Result<(), VecError> {
        let cap = self.capacity();
        let new_cap = if cap == 0 { 4 } else { cap.checked_mul(2).ok_or(VecError::CapacityOverflow)? };
        self.reserve(new_cap)
    }

    // ---- Lab 1.1: TODO ----
    //
    // reserve: Ok(()) if cap <= capacity(); Err(CapacityOverflow) if cap > max_capacity(),
    //   checked BEFORE allocating. Otherwise build a new Box<[Option<T>]> of cap Nones
    //   ((0..cap).map(|_| None).collect()), MOVE the elements over with Option::take(),
    //   replace self.slots, count the realloc.
    // push / insert: grow() when full. insert shifts i..len one place right: from the end,
    //   or with slice::rotate_right on slots[i..=len] (slots[len] is the spare None).
    // pop / remove: Option::take() moves the value out and leaves None behind.

    /// Make room for at least `cap` elements. Smaller than the capacity: nothing to do.
    /// On error nothing changes.
    pub fn reserve(&mut self, cap: usize) -> Result<(), VecError> {
        todo!("reserve")
    }

    pub fn push(&mut self, x: T) -> Result<(), VecError> {
        todo!("push")
    }

    pub fn pop(&mut self) -> Option<T> {
        todo!("pop")
    }

    /// Insert at index `i`, shifting `i..` one place right. `i == len()` appends.
    pub fn insert(&mut self, i: usize, x: T) -> Result<(), VecError> {
        todo!("insert")
    }

    /// Remove and return the element at `i`, shifting `i + 1..` one place left.
    pub fn remove(&mut self, i: usize) -> Result<T, VecError> {
        todo!("remove")
    }
}
