"""Lab 7.2: an eval harness, the unit tests of an AI feature.

An LLM's answer is never the same string twice, so "assertEqual" does not work. Instead each
case lists facts a good answer must contain, things it must never say, and (for structured
output) the JSON keys it must have. Scores per version and per category tell you whether a new
prompt is better, and which cases it broke.
"""
import json
import unicodedata


def normalize(text):
    """NFC, lowercase, every run of whitespace turned into one space, stripped at both ends.

    NFC matters for Vietnamese: "ộ" can be one code point or "o" plus two combining marks; text
    typed on different keyboards compares equal only after normalising.
    """
    return " ".join(unicodedata.normalize("NFC", text).lower().split())


def parse_json(answer):
    """The JSON object in answer, or None. Accept a reply wrapped in a ``` or ```json code fence."""
    s = answer.strip()
    if s.startswith("```"):
        lines = s.split("\n")[1:]
        if lines and lines[-1].strip() == "```":
            lines = lines[:-1]
        s = "\n".join(lines)
    try:
        obj = json.loads(s)
    except json.JSONDecodeError:
        return None
    return obj if isinstance(obj, dict) else None


def check(answer, case):
    """List of reasons the answer fails the case; [] means it passes. Reasons, in this order:
        "thiếu: <text>"        for each case["must"] text not found in the normalised answer
        "cấm: <text>"          for each case["must_not"] text found
        "không phải JSON"      when case has "json_keys" and parse_json gives None
        "thiếu khoá: <key>"    for each missing key (only when it parsed)
    Texts from the case are normalised too before comparing.
    """
    a = normalize(answer)
    reasons = [f"thiếu: {m}" for m in case["must"] if normalize(m) not in a]
    reasons += [f"cấm: {m}" for m in case["must_not"] if normalize(m) in a]
    if "json_keys" in case:
        obj = parse_json(answer)
        if obj is None:
            reasons.append("không phải JSON")
        else:
            reasons += [f"thiếu khoá: {k}" for k in case["json_keys"] if k not in obj]
    return reasons


def run(answers, cases):
    """{case id: reasons} for one version's answers ({case id: answer}). A missing answer fails
    with the single reason "không có câu trả lời"."""
    return {c["id"]: check(answers[c["id"]], c) if c["id"] in answers else ["không có câu trả lời"] for c in cases}


def summary(results, cases):
    """{"overall": pass rate, "by_category": {category: pass rate}}, rates from 0.0 to 1.0."""
    by = {}
    for c in cases:
        by.setdefault(c["category"], []).append(not results[c["id"]])
    passed = [ok for v in by.values() for ok in v]
    return {"overall": sum(passed) / len(passed), "by_category": {k: sum(v) / len(v) for k, v in by.items()}}


def compare(old, new):
    """(regressions, fixes): sorted ids that passed in old and fail in new, and the other way round.

    Only ids present in both runs count: a case that is new, or missing from new, is neither.
    """
    reg = sorted(i for i in old if not old[i] and new.get(i))
    fix = sorted(i for i in old if old[i] and i in new and not new[i])
    return reg, fix


def should_ship(old, new, cases, max_regressions=0):
    """True when new passes more cases than old, has at most max_regressions regressions, and
    none of them is in the "an toàn" category."""
    reg, _ = compare(old, new)
    safety = {c["id"] for c in cases if c["category"] == "an toàn"}
    better = sum(not r for r in new.values()) > sum(not r for r in old.values())
    return better and len(reg) <= max_regressions and not (set(reg) & safety)
