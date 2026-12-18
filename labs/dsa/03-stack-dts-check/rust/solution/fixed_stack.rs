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
        if self.top == N {
            return Err(x);
        }
        self.items[self.top] = Some(x);
        self.top += 1;
        Ok(())
    }

    pub fn pop(&mut self) -> Option<T> {
        if self.top == 0 {
            return None;
        }
        self.top -= 1;
        self.items[self.top].take()
    }

    pub fn peek(&self) -> Option<&T> {
        self.top.checked_sub(1).and_then(|i| self.items[i].as_ref())
    }
}
