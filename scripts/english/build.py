"""Build src/data/english-phrases.json from phrases_a.py and phrases_b.py.

Day order: topics take turns (work, social, daily, …) so no week is all one topic.
The output order is frozen once published: running this again must give the same file, and
new phrases go into NEW_* lists that are appended after the existing ones (never reshuffled).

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

KIND = {"c": "collocation", "p": "phrasal verb", "i": "idiom", "e": "expression"}
GROUPS = [
    ("work", A.WORK), ("social", A.SOCIAL), ("daily", A.DAILY), ("meeting", A.MEETING),
    ("feeling", B.FEELING), ("email", A.EMAIL), ("time", B.TIME), ("tech", A.TECH),
    ("opinion", B.OPINION), ("money", B.MONEY), ("travel", B.TRAVEL), ("health", B.HEALTH),
]


def slug(s: str) -> str:
    return re.sub(r"[^a-z0-9]+", "-", s.lower()).strip("-")


def main() -> None:
    out, seen = [], set()
    longest = max(len(g) for _, g in GROUPS)
    for i in range(longest):
        for tag, group in GROUPS:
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
    dest = HERE.parents[1] / "src/data/english-phrases.json"
    dest.write_text(json.dumps(out, ensure_ascii=False, indent=1) + "\n", encoding="utf-8")
    print(f"{len(out)} phrases -> {dest.relative_to(HERE.parents[1])}")


if __name__ == "__main__":
    main()
