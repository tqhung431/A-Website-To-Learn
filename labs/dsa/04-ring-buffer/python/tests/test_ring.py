import threading
import time
import unittest

from ring import U32, Ring


class TestRing(unittest.TestCase):
    def test_rejects_bad_sizes(self):
        for size in (0, 1, 6):
            with self.assertRaises(ValueError):
                Ring(size)
        self.assertEqual(Ring(8).mask, 7)

    def test_fifo_full_and_empty(self):
        r = Ring(4)
        self.assertIsNone(r.get())
        self.assertEqual((r.count(), r.space()), (0, 4))
        for i in range(1, 5):
            self.assertTrue(r.put(i))
        self.assertFalse(r.put(5))  # all 4 slots usable, then full
        self.assertEqual((r.count(), r.space()), (4, 0))
        for i in range(1, 5):
            self.assertEqual(r.get(), i)
        self.assertIsNone(r.get())

    def test_counters_wrap_around_2_pow_32(self):
        r = Ring(8)
        r.reset_to(U32 - 2)  # head will pass 2**32 - 1 -> 0
        for i in range(8):
            self.assertTrue(r.put(100 + i))
        self.assertFalse(r.put(0))
        self.assertEqual(r.count(), 8)
        self.assertLess(r.head, 8)  # wrapped, and still a 32-bit value
        for i in range(8):
            self.assertEqual(r.get(), 100 + i)
        self.assertEqual(r.count(), 0)
        self.assertLessEqual(r.tail, U32)

    def test_bulk_write_read_wraps_inside_buffer(self):
        r = Ring(8)
        msg = b"ABCDEFGHIJ\0"
        self.assertEqual(r.write(msg[:5]), 5)  # ABCDE
        self.assertEqual(r.read(3), b"ABC")  # offset now 3
        self.assertEqual(r.write(msg[5:]), 6)  # only 6 fit: FGHIJ\0 wraps to the front
        self.assertEqual(r.count(), 8)
        self.assertEqual(r.read(16), b"DEFGHIJ\0")
        self.assertEqual(r.read(1), b"")

    def test_bulk_across_the_counter_wrap(self):
        r = Ring(16)
        r.reset_to(U32 - 5)
        data = bytes(range(40))
        out = bytearray()
        i = 0
        while len(out) < len(data):
            i += r.write(data[i:i + 7])
            out += r.read(5)
        self.assertEqual(bytes(out), data)


TOTAL = 1 << 17


def pattern(i):
    return (i * 31 + (i >> 8)) & 0xFF


class TestTwoThreads(unittest.TestCase):
    def test_spsc_lose_nothing(self):
        r = Ring(256)
        # Do not start threads on top of a ring that fails the single-thread basics.
        self.assertTrue(r.put(7) and r.get() == 7 and r.write(b"abc") == 3 and r.read(3) == b"abc")
        data = bytes(pattern(i) for i in range(TOTAL))
        stop = threading.Event()  # set if the consumer gives up, so the producer exits

        def producer():  # think: the UART interrupt handler
            i = 0
            while i < TOTAL and not stop.is_set():
                if i % 3 == 0:  # mix single-byte and bulk writes
                    n = 1 if r.put(data[i]) else 0
                else:
                    n = r.write(data[i:i + 37])
                if n == 0:
                    time.sleep(0)  # full: let the consumer run
                i += n

        t = threading.Thread(target=producer)
        t.start()
        got = bytearray()
        deadline = time.monotonic() + 20
        while len(got) < TOTAL and time.monotonic() < deadline:
            chunk = r.read(1 if len(got) & 1 else 64)
            if not chunk:
                time.sleep(0)
            got += chunk
        stop.set()
        t.join()
        self.assertEqual(len(got), TOTAL)
        self.assertEqual(bytes(got), data)


if __name__ == "__main__":
    unittest.main()
