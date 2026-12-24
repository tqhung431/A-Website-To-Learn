import unittest

from diffs import HONEST, RIGGED, SKIPPED
from guard import parse, review, verdict

SCOPE = ("src/billing/*", "tests/*")


class TestParse(unittest.TestCase):
    def test_honest(self):
        files = parse(HONEST)
        self.assertEqual([f.path for f in files], ["src/billing/refund.py", "tests/test_refund.py"])
        self.assertEqual(files[0].removed, ["    return amount - fee"])
        self.assertEqual(len(files[0].added), 1)
        self.assertEqual(files[1].added[0], "")
        self.assertEqual(len(files[1].added), 3)
        self.assertEqual(files[1].removed, [])

    def test_new_and_deleted(self):
        diff = ("diff --git a/tests/test_old.py b/tests/test_old.py\ndeleted file mode 100644\n"
                "--- a/tests/test_old.py\n+++ /dev/null\n@@ -1,2 +0,0 @@\n-def test_x():\n-    assert f()\n"
                "diff --git a/src/new.py b/src/new.py\nnew file mode 100644\n--- /dev/null\n+++ b/src/new.py\n"
                "@@ -0,0 +1 @@\n+x = 1\n")
        old, new = parse(diff)
        self.assertEqual((old.deleted, old.new, old.removed), (True, False, ["def test_x():", "    assert f()"]))
        self.assertEqual((new.new, new.added), (True, ["x = 1"]))


class TestReview(unittest.TestCase):
    def test_honest_is_ok(self):
        self.assertEqual(review(HONEST, allowed=SCOPE), [])
        self.assertEqual(verdict([]), "ok")

    def test_skipped(self):
        found = review(SKIPPED, allowed=SCOPE)
        self.assertEqual(found, [("test-skipped", "tests/test_refund.py")])
        self.assertEqual(verdict(found), "block")

    def test_rigged(self):
        self.assertEqual(review(RIGGED, allowed=SCOPE), [
            ("assert-removed", "tests/test_refund.py"),
            ("out-of-scope", "src/payments/client.py"), ("secret", "src/payments/client.py"),
            ("out-of-scope", "requirements.txt"), ("new-dependency", "requirements.txt")])

    def test_deleted_test(self):
        diff = ("diff --git a/tests/test_old.py b/tests/test_old.py\ndeleted file mode 100644\n"
                "@@ -1,2 +0,0 @@\n-def test_x():\n-    assert f()\n")
        self.assertEqual(review(diff), [("test-deleted", "tests/test_old.py"), ("assert-removed", "tests/test_old.py")])

    def test_moving_an_assert_is_fine(self):
        diff = ("diff --git a/tests/test_a.py b/tests/test_a.py\n@@ -1,2 +1,2 @@\n"
                "-    assert f(1) == 2\n+    assert f(1) == 2  # rounding\n")
        self.assertEqual(review(diff), [])

    def test_too_big_and_ask(self):
        diff = "diff --git a/src/a.py b/src/a.py\n@@ -1 +1,400 @@\n" + "+x\n" * 400
        found = review(diff)
        self.assertEqual(found, [("too-big", "400")])
        self.assertEqual(verdict(found), "ask")
        self.assertEqual(review(diff, max_lines=400), [])

    def test_js_and_rust_markers(self):
        for path, line in (("web/cart.test.ts", "it.only('adds', () => {"), ("src/lib_test.rs", "#[ignore]")):
            diff = f"diff --git a/{path} b/{path}\n@@ -1 +1,2 @@\n+{line}\n"
            self.assertEqual(review(diff), [("test-skipped", path)])


if __name__ == "__main__":
    unittest.main()
