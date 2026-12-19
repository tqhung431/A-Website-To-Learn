"""Lab 2.1: the error report of dts_check (given)."""
from dataclasses import dataclass
from enum import Enum

DTS_MAX_DEPTH = 64


class Kind(Enum):
    UNEXPECTED_CLOSE = "unexpected closing bracket"
    MISMATCH = "wrong closing bracket"
    UNCLOSED = "bracket never closed"
    TOO_DEEP = f"more than {DTS_MAX_DEPTH} brackets nested"
    UNTERMINATED = "string or comment never closed"


@dataclass(frozen=True)
class DtsError:
    kind: Kind
    line: int  # 1-based position of the offending character
    col: int
    found: str  # the character at line:col
    expected: str | None = None  # for MISMATCH / UNCLOSED: the closer that was needed

    def __str__(self):
        hint = f", expected '{self.expected}'" if self.expected else ""
        return f"{self.line}:{self.col}: {self.kind.value} '{self.found}'{hint}"
