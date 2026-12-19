"""Lab 2.2: a single-producer, single-consumer ring buffer of bytes. Reference solution.

head and tail are free-running 32-bit counters, like the C version's uint32_t: they are
only reduced to a buffer index with `& mask` when used, and they wrap from 2**32 - 1 to 0.
Python ints never overflow, so the wrap is done by hand with `& U32`.
The producer only ever writes head, the consumer only ever writes tail: that is what
makes the ring safe for two threads without a lock.
"""
U32 = 0xFFFF_FFFF


class Ring:
    def __init__(self, size):
        if size < 2 or size & (size - 1):
            raise ValueError(f"size {size} is not a power of two >= 2")
        self.buf = bytearray(size)
        self.mask = size - 1
        self.head = 0  # next index to write: only the producer stores it
        self.tail = 0  # next index to read: only the consumer stores it

    def reset_to(self, start):
        """Given: an empty ring whose counters start at `start` (to test the wrap)."""
        self.head = self.tail = start & U32

    def count(self):
        """Bytes waiting to be read. Correct across the wrap: (head - tail) mod 2**32."""
        return (self.head - self.tail) & U32

    def space(self):
        return self.mask + 1 - self.count()

    def put(self, b):
        if self.count() == self.mask + 1:
            return False
        self.buf[self.head & self.mask] = b
        self.head = (self.head + 1) & U32  # publish after the byte is stored
        return True

    def get(self):
        if self.count() == 0:
            return None
        b = self.buf[self.tail & self.mask]
        self.tail = (self.tail + 1) & U32  # free the slot after the byte is read
        return b

    def write(self, data):
        n = min(len(data), self.space())
        off = self.head & self.mask
        first = min(n, len(self.buf) - off)  # up to the end of the buffer
        self.buf[off:off + first] = data[:first]
        self.buf[:n - first] = data[first:n]  # the rest wraps to the front
        self.head = (self.head + n) & U32
        return n

    def read(self, n):
        n = min(n, self.count())
        off = self.tail & self.mask
        first = min(n, len(self.buf) - off)
        out = bytes(self.buf[off:off + first]) + bytes(self.buf[:n - first])
        self.tail = (self.tail + n) & U32
        return out
