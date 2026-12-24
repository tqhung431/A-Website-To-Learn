"""Scripted sessions for the tests and the demo. (Given.)"""
from fake import Reply

BUGGY = {"calc.py": "def add(a, b):\n    return a - b\n", "test_calc.py": "assert add(2, 3) == 5\n"}


def fix_the_bug():
    """A model that explores, reproduces, fixes, verifies and reports: the loop of a good session."""
    return [
        Reply("Đọc code trước.", "read_file", {"path": "calc.py"}, 1200, 60),
        Reply("Chạy test để thấy lỗi.", "run_tests", {}, 1350, 40),
        Reply("add trừ thay vì cộng. Sửa.", "edit_file", {"path": "calc.py", "old": "a - b", "new": "a + b"}, 1500, 90),
        Reply("Chạy lại test.", "run_tests", {}, 1650, 40),
        Reply("Xong: add dùng phép trừ; đã đổi thành phép cộng, test_add qua (1 passed).", None, {}, 1750, 70),
    ]


def stuck():
    """A model that keeps running the same failing test without changing anything."""
    return [Reply("Chạy test.", "run_tests", {}, 1200, 30) for _ in range(10)]


def wanders():
    """A model that keeps reading files and never finishes."""
    return [Reply("Đọc thêm.", "read_file", {"path": p}, 3000 + 900 * i, 50)
            for i, p in enumerate(["calc.py", "test_calc.py", "nope.py"] * 4)]
