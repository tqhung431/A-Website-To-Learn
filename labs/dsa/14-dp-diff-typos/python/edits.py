"""Lab 7.2 (given): the line-diff result type and the "did you mean" helper."""
from dataclasses import dataclass
from enum import Enum


class Op(Enum):
    SAME = " "  # the line is in both
    DELETE = "-"  # only in a
    INSERT = "+"  # only in b


@dataclass(frozen=True)
class Edit:
    op: Op
    ai: int  # index into a (for SAME and DELETE)
    bi: int  # index into b (for SAME and INSERT)


def suggest(word, dict_words, maxdist, edit_distance):
    """Index of the word in dict_words closest to word with distance <= maxdist (the first
    one on ties), or None. edit_distance is passed in so this file needs no import of yours."""
    best, best_d = None, maxdist + 1
    for i, w in enumerate(dict_words):
        d = edit_distance(word, w)
        if d < best_d:
            best, best_d = i, d
    return best
