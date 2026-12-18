/// A stack of at most N items in a fixed array: no allocation after creation.
pub struct FixedStack<T, const N: usize> {
    items: [Option<T>; N],
    top: usize, // number of items; items[top - 1] is the top
}

impl<T, const N: usize> Default for FixedStack<T, N> {
    fn default() -> Self {
        Self::new()
    }
}

// TODO (Lab 2.1): push, pop and peek. items[..top] are Some, the rest None.
// Option::take() moves the value out of a slot and leaves None behind.
impl<T, const N: usize> FixedStack<T, N> {
    pub fn new() -> Self {
        FixedStack { items: std::array::from_fn(|_| None), top: 0 }
    }

    pub fn len(&self) -> usize {
        self.top
    }

    pub fn is_empty(&self) -> bool {
        self.top == 0
    }

    /// Push x, or hand it back in Err if the stack is full.
    pub fn push(&mut self, x: T) -> Result<(), T> {
        todo!("push")
    }

    pub fn pop(&mut self) -> Option<T> {
        todo!("pop")
    }

    pub fn peek(&self) -> Option<&T> {
        todo!("peek")
    }
}
