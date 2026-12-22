"""Build src/data/english-phrases.json from phrases_a.py … phrases_d.py.

Day order: topics take turns (work, social, daily, …) so no week is all one topic.
The output order is frozen once published: running this again must give the same file, and
new phrases go into a new batch (a new phrases_*.py file) that is appended after the existing
batches, never mixed into them.

Batch 1 (days 1–180): phrases_a.py, phrases_b.py. Batch 2 (days 181–360): phrases_c.py, phrases_d.py.

    python3 scripts/english/build.py
"""
import json
import pathlib
import re
import sys

HERE = pathlib.Path(__file__).parent
sys.path.insert(0, str(HERE))
import phrases_a as A  # noqa: E402
import phrases_b as B  # noqa: E402
import phrases_c as C  # noqa: E402
import phrases_d as D  # noqa: E402

KIND = {"c": "collocation", "p": "phrasal verb", "i": "idiom", "e": "expression"}
ORDER = ["work", "social", "daily", "meeting", "feeling", "email", "time", "tech", "opinion", "money", "travel", "health"]


def batch(*mods):
    """The topic lists of one batch, in the day order above."""
    return [(tag, next(getattr(m, tag.upper()) for m in mods if hasattr(m, tag.upper()))) for tag in ORDER]


BATCHES = [batch(A, B), batch(C, D)]


def slug(s: str) -> str:
    return re.sub(r"[^a-z0-9]+", "-", s.lower()).strip("-")


def main() -> None:
    out, seen = [], set()
    for groups in BATCHES:
        add(groups, out, seen)
    dest = HERE.parents[1] / "src/data/english-phrases.json"
    dest.write_text(json.dumps(out, ensure_ascii=False, indent=1) + "\n", encoding="utf-8")
    print(f"{len(out)} phrases -> {dest.relative_to(HERE.parents[1])}")


def add(groups, out, seen) -> None:
    """Append one batch: topics take turns, one phrase each."""
    longest = max(len(g) for _, g in groups)
    for i in range(longest):
        for tag, group in groups:
            if i >= len(group):
                continue
            phrase, pattern, kind, vi, note, wrong, examples = group[i]
            pid = slug(phrase)
            assert pid not in seen, f"duplicate phrase: {phrase}"
            assert len(examples) == 2, phrase
            seen.add(pid)
            item = {"id": pid, "phrase": phrase, "kind": KIND[kind], "tag": tag, "vi": vi, "note": note,
                    "examples": [list(e) for e in examples]}
            if pattern:
                item["pattern"] = pattern
            if wrong:
                item["wrong"] = wrong
            out.append(item)


if __name__ == "__main__":
    main()
