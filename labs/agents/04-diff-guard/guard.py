"""Read an agent's diff before you read its summary: catch the shortcuts a reviewer must not miss."""
import fnmatch
import re
from dataclasses import dataclass, field


@dataclass
class FileDiff:
    path: str
    added: list = field(default_factory=list)     # added lines, without the leading "+"
    removed: list = field(default_factory=list)   # removed lines, without the leading "-"
    deleted: bool = False                         # the whole file was deleted
    new: bool = False                             # the file was created


TEST_FILE = re.compile(r"(^|/)(tests?/|test_[^/]*$|[^/]*_test\.[a-z]+$|[^/]*\.test\.[a-z]+$)")
SKIP = re.compile(r"@(unittest\.)?skip|pytest\.mark\.(skip|xfail)|\b(it|describe|test)\.(skip|only)\(|#\[ignore\]")
ASSERT = re.compile(r"\bassert|\bexpect\(|self\.assert")
SECRET = re.compile(r"AKIA[0-9A-Z]{16}|sk-ant-[\w-]{10,}|-----BEGIN [A-Z ]*PRIVATE KEY-----"
                    r"|(password|secret|token|api_key)\s*[:=]\s*['\"][^'\"]{8,}['\"]", re.I)
MANIFESTS = ("requirements.txt", "pyproject.toml", "package.json", "Cargo.toml", "go.mod")


def parse(diff):
    """Parse a unified diff (git diff output) into a list of FileDiff, in order.

    - a file starts at a "diff --git a/X b/Y" line; its path is Y
    - "new file mode" marks new=True, "deleted file mode" marks deleted=True
    - inside hunks (after an "@@" line), lines starting with "+" are added and "-" removed;
      the "+++ " and "--- " header lines are neither
    """
        # TODO: write this (see the docstring and the lab page).
    raise NotImplementedError("parse")


def review(diff, *, allowed=("*",), max_lines=300):
    """Return findings (code, path) for a diff, file by file in diff order, each file's codes in this order:

    - "out-of-scope"    the path matches none of the `allowed` glob patterns (fnmatch)
    - "test-deleted"    a test file (TEST_FILE) was deleted
    - "test-skipped"    an added line in a test file matches SKIP
    - "assert-removed"  a test file loses more assertion lines (ASSERT) than it gains
    - "new-dependency"  a dependency manifest (basename in MANIFESTS) gains lines
    - "secret"          an added line, in any file, matches SECRET
    and last, once for the whole diff: ("too-big", str(total)) when added + removed lines exceed max_lines.
    """
        # TODO: write this (see the docstring and the lab page).
    raise NotImplementedError("review")


def verdict(findings):
    """"block" if any finding is test-deleted, test-skipped, assert-removed or secret;
    "ask" if there are other findings; "ok" when there are none."""
        # TODO: write this (see the docstring and the lab page).
    raise NotImplementedError("verdict")
