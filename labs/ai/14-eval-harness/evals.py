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
    # TODO: unicodedata.normalize("NFC", text).lower(), then " ".join(...split()).
    raise NotImplementedError("normalize")


def parse_json(answer):
    """The JSON object in answer, or None. Accept a reply wrapped in a ``` or ```json code fence."""
    # TODO: strip; if it starts with ``` drop the first line and a final ``` line; json.loads in
    # a try block (json.JSONDecodeError -> None); only a dict counts.
    raise NotImplementedError("parse_json")


def check(answer, case):
    """List of reasons the answer fails the case; [] means it passes. Reasons, in this order:
        "thiếu: <text>"        for each case["must"] text not found in the normalised answer
        "cấm: <text>"          for each case["must_not"] text found
        "không phải JSON"      when case has "json_keys" and parse_json gives None
        "thiếu khoá: <key>"    for each missing key (only when it parsed)
    Texts from the case are normalised too before comparing.
    """
    raise NotImplementedError("check")


def run(answers, cases):
    """{case id: reasons} for one version's answers ({case id: answer}). A missing answer fails
    with the single reason "không có câu trả lời"."""
    raise NotImplementedError("run")


def summary(results, cases):
    """{"overall": pass rate, "by_category": {category: pass rate}}, rates from 0.0 to 1.0."""
    raise NotImplementedError("summary")


def compare(old, new):
    """(regressions, fixes): sorted ids that passed in old and fail in new, and the other way round.

    Only ids present in both runs count: a case that is new, or missing from new, is neither.
    """
    raise NotImplementedError("compare")


def should_ship(old, new, cases, max_regressions=0):
    """True when new passes more cases than old, has at most max_regressions regressions, and
    none of them is in the "an toàn" category."""
    raise NotImplementedError("should_ship")
