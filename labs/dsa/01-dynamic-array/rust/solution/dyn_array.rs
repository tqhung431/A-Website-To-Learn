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

    // ---- Lab 1.1 ----

    /// Make room for at least `cap` elements. Smaller than the capacity: nothing to do.
    /// On error nothing changes.
    pub fn reserve(&mut self, cap: usize) -> Result<(), VecError> {
        if cap <= self.capacity() {
            return Ok(());
        }
        if cap > Self::max_capacity() {
            return Err(VecError::CapacityOverflow); // refuse BEFORE allocating
        }
        let mut new: Box<[Option<T>]> = (0..cap).map(|_| None).collect();
        for (dst, src) in new.iter_mut().zip(self.slots[..self.len].iter_mut()) {
            *dst = src.take(); // move, not copy: works for any T
        }
        self.slots = new; // the old buffer is dropped here
        self.reallocs += 1;
        Ok(())
    }

    pub fn push(&mut self, x: T) -> Result<(), VecError> {
        if self.len == self.capacity() {
            self.grow()?;
        }
        self.slots[self.len] = Some(x);
        self.len += 1;
        Ok(())
    }

    pub fn pop(&mut self) -> Option<T> {
        if self.len == 0 {
            return None;
        }
        self.len -= 1;
        self.slots[self.len].take()
    }

    /// Insert at index `i`, shifting `i..` one place right. `i == len()` appends.
    pub fn insert(&mut self, i: usize, x: T) -> Result<(), VecError> {
        if i > self.len {
            return Err(VecError::OutOfRange);
        }
        if self.len == self.capacity() {
            self.grow()?;
        }
        // slots[len] is None: rotating i..=len one place right moves it to i.
        self.slots[i..=self.len].rotate_right(1);
        self.slots[i] = Some(x);
        self.len += 1;
        Ok(())
    }

    /// Remove and return the element at `i`, shifting `i + 1..` one place left.
    pub fn remove(&mut self, i: usize) -> Result<T, VecError> {
        if i >= self.len {
            return Err(VecError::OutOfRange);
        }
        let x = self.slots[i].take();
        self.slots[i..self.len].rotate_left(1); // the None goes to the end of the used part
        self.len -= 1;
        Ok(x.expect("slots[..len] are Some"))
    }
}
