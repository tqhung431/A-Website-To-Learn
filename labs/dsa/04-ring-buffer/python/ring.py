"""Lab 2.2: a single-producer, single-consumer ring buffer of bytes.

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

    # TODO (Lab 2.2).
    #
    # put(b):      producer. False if full; else buf[head & mask] = b, THEN advance head
    #              (head = (head + 1) & U32). The order matters: the consumer may read the
    #              byte as soon as it sees the new head.
    # get():       consumer. None if empty; else take buf[tail & mask], THEN advance tail.
    # write(data): producer, bulk. Copy min(len(data), space()) bytes in at most TWO slice
    #              assignments (up to the end of buf, then from the front); advance head
    #              once at the end. Return the number of bytes written.
    # read(n):     consumer, bulk. Up to n bytes as `bytes`, also in at most two slices;
    #              advance tail once at the end.

    def put(self, b):
        raise NotImplementedError("put")

    def get(self):
        raise NotImplementedError("get")

    def write(self, data):
        raise NotImplementedError("write")

    def read(self, n):
        raise NotImplementedError("read")
