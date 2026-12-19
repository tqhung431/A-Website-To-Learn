"""Lab 7.1 (given): features, the result type and a packed bit table."""
from dataclasses import dataclass


@dataclass
class Feature:
    name: str
    kib: int  # flash cost
    value: int  # benefit


@dataclass
class KnapsackResult:
    value: int  # best total value
    chosen: list  # one bool per feature: the subset that reaches it


class BitTable:
    """rows x cols bits, all clear, packed 8 to a byte (a list of bools would cost 8 bytes
    per entry: 64 times more)."""

    def __init__(self, rows, cols):
        self.bytes_per_row = (cols + 7) // 8
        self.bits = bytearray(rows * self.bytes_per_row)

    def set(self, r, c):
        self.bits[r * self.bytes_per_row + c // 8] |= 1 << (c % 8)

    def get(self, r, c):
        return bool(self.bits[r * self.bytes_per_row + c // 8] >> (c % 8) & 1)

    def nbytes(self):
        return len(self.bits)


def parse_features(text):
    """Lines "name kib value"; '#' starts a comment line."""
    out = []
    for line in text.splitlines():
        parts = line.split()
        if not line.startswith("#") and len(parts) >= 3:
            out.append(Feature(parts[0], int(parts[1]), int(parts[2])))
    return out
