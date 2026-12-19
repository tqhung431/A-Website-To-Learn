import unittest
from pathlib import Path

from hlist import HListHead, HListNode, hlist_add_head, hlist_del, hlist_iter
from kconfig import merge_file, parse_line, write_config
from symtab import SYMTAB_SIZE, SetResult, SymTab, fnv1a

SAMPLES = Path(__file__).resolve().parents[2] / "samples"


class TestHList(unittest.TestCase):
    def test_fnv1a_vectors(self):
        # Published FNV-1a 32-bit test vectors.
        self.assertEqual(fnv1a(""), 0x811C9DC5)
        self.assertEqual(fnv1a("a"), 0xE40C292C)
        self.assertEqual(fnv1a("foobar"), 0xBF9CF968)
        self.assertEqual(fnv1a("\xff"), 0x109DD2B7)  # UTF-8 bytes c3 bf: hash bytes, not chars

    def test_add_and_del(self):
        h = HListHead()
        nodes = {v: HListNode(v) for v in (1, 2, 3)}
        for v in (1, 2, 3):
            hlist_add_head(nodes[v], h)
        self.assertEqual(list(hlist_iter(h)), [3, 2, 1])
        self.assertIs(nodes[3].pprev, h)
        self.assertIs(nodes[1].pprev, nodes[2])
        hlist_del(nodes[2])  # middle
        self.assertEqual(list(hlist_iter(h)), [3, 1])
        self.assertIs(nodes[1].pprev, nodes[3])
        self.assertIsNone(nodes[2].pprev)
        hlist_del(nodes[3])  # first: no special case
        self.assertEqual(list(hlist_iter(h)), [1])
        self.assertIs(nodes[1].pprev, h)
        hlist_del(nodes[1])  # the last one left
        self.assertIsNone(h.next)


class TestSymTab(unittest.TestCase):
    def test_set_find_replace(self):
        t = SymTab()
        self.assertIsNone(t.find("CONFIG_VFAT_FS"))
        self.assertIs(t.set("CONFIG_VFAT_FS", "m"), SetResult.ADDED)
        self.assertEqual(t.find("CONFIG_VFAT_FS").value, "m")
        self.assertIs(t.set("CONFIG_VFAT_FS", "m"), SetResult.UNCHANGED)
        self.assertIs(t.set("CONFIG_VFAT_FS", "y"), SetResult.REPLACED)
        self.assertEqual((t.find("CONFIG_VFAT_FS").value, len(t)), ("y", 1))
        self.assertIsNone(t.find("CONFIG_VFAT"))  # a prefix is a different key

    def test_colliding_names_share_a_bucket(self):
        seen = {}
        for i in range(2000):  # birthday paradox: a collision comes quickly
            name = f"CONFIG_A{i}"
            b = fnv1a(name) & (SYMTAB_SIZE - 1)
            if b in seen:
                a, bname = seen[b], name
                break
            seen[b] = name
        t = SymTab()
        self.assertIs(t.set(a, "1"), SetResult.ADDED)
        self.assertIs(t.set(bname, "2"), SetResult.ADDED)
        self.assertEqual((t.find(a).value, t.find(bname).value), ("1", "2"))
        self.assertEqual(len(t.bucket(b)), 2)
        self.assertTrue(t.remove(a))  # given remove() uses your hlist_del
        self.assertIsNone(t.find(a))
        self.assertEqual(t.find(bname).value, "2")

    def test_ten_thousand_symbols(self):
        t = SymTab()
        for i in range(10_000):
            self.assertIs(t.set(f"CONFIG_SYM_{i}", str(i)), SetResult.ADDED)
        for i in range(10_000):
            self.assertEqual(t.find(f"CONFIG_SYM_{i}").value, str(i))
        longest, empty = t.stats()
        # About 19.5 per bucket on average; a working hash keeps the worst under 40.
        self.assertTrue(0 < longest < 40, longest)
        self.assertEqual(empty, 0)
        t.clear()
        self.assertEqual(len(t), 0)
        self.assertIsNone(t.find("CONFIG_SYM_1"))

    def test_find_looks_in_one_bucket(self):
        # find() must hash to a bucket, not scan the list of all symbols.
        class Hidden(list):
            def _scan(self, *args):
                raise AssertionError("find() scanned every symbol instead of one bucket")

            __iter__ = __getitem__ = __contains__ = index = _scan

        t = SymTab()
        for i in range(2000):
            t.set(f"CONFIG_SYM_{i}", "y")
        t.syms = Hidden(t.syms)
        for i in range(0, 2000, 7):
            self.assertEqual(t.find(f"CONFIG_SYM_{i}").name, f"CONFIG_SYM_{i}")
        self.assertIsNone(t.find("CONFIG_NOT_THERE"))

    def test_first_seen_order_is_kept(self):
        t = SymTab()
        for n, v in (("CONFIG_C", "y"), ("CONFIG_A", "y"), ("CONFIG_B", "y"), ("CONFIG_C", "m")):
            t.set(n, v)  # the replace of C must not move it to the end
        self.assertEqual([s.name for s in t.syms], ["CONFIG_C", "CONFIG_A", "CONFIG_B"])
        self.assertEqual(write_config(t), "CONFIG_C=m\nCONFIG_A=y\nCONFIG_B=y\n")


class TestKconfig(unittest.TestCase):
    def test_parse_config_lines(self):
        self.assertEqual(parse_line("CONFIG_VFAT_FS=m\n"), ("CONFIG_VFAT_FS", "m"))
        self.assertEqual(parse_line("# CONFIG_DEBUG_INFO is not set\n"), ("CONFIG_DEBUG_INFO", "n"))
        self.assertIsNone(parse_line("# Kernel hacking\n"))
        self.assertIsNone(parse_line("\n"))
        self.assertEqual(parse_line('CONFIG_CMDLINE="a=b c"\n'), ("CONFIG_CMDLINE", '"a=b c"'))

    def test_merge_sample_fragments(self):
        t, log = SymTab(), []
        self.assertEqual(merge_file(t, SAMPLES / "base.config", log), 10)
        self.assertEqual(merge_file(t, SAMPLES / "frag.cfg", log), 5)
        self.assertEqual(len(t), 11)
        self.assertEqual(t.find("CONFIG_VFAT_FS").value, "y")
        self.assertEqual(t.find("CONFIG_DEBUG_INFO").value, "y")
        self.assertEqual(t.find("CONFIG_USB_SERIAL").value, "n")
        self.assertEqual(t.syms[-1].name, "CONFIG_DYNAMIC_DEBUG")
        self.assertEqual(len(log), 3)  # LOG_BUF_SHIFT is set to the same value: no message

