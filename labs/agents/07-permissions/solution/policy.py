"""Deterministic guard rails: permission rules an agent cannot talk its way past.

A rule is "Tool" (any use of the tool) or "Tool(pattern)", in the spirit of Claude Code's permission
rules (simplified here; see its docs for the real syntax):
    Bash(git commit *)        a shell command, glob-matched (fnmatch) against the whole command
    Read(.env)  Edit(src/*)   a path, glob-matched; a leading "./" is ignored on both sides
    WebFetch(domain:x.org)    the host of the URL equals x.org or ends with ".x.org"
"""
import fnmatch
import re
from urllib.parse import urlparse

ORDER = {"allow": 0, "ask": 1, "deny": 2}
SPLIT = re.compile(r"\s*(?:&&|\|\||;|\|)\s*")


def parse_rule(rule):
    """"Bash(git status)" -> ("Bash", "git status"); "Read" -> ("Read", None)."""
    # Reference solution.
    m = re.fullmatch(r"(\w+)(?:\((.*)\))?", rule.strip())
    if not m:
        raise ValueError(f"bad rule: {rule!r}")
    return m.group(1), m.group(2)


def matches(rule, tool, arg):
    """Does one rule match a tool call? See the module docstring for the three kinds of pattern."""
    # Reference solution.
    rtool, pat = parse_rule(rule)
    if rtool != tool:
        return False
    if pat is None:
        return True
    if pat.startswith("domain:"):
        host = (urlparse(arg).hostname or "").lower()
        dom = pat[len("domain:"):].lower()
        return host == dom or host.endswith("." + dom)
    if tool in ("Read", "Edit", "Write"):
        return fnmatch.fnmatchcase(arg.removeprefix("./"), pat.removeprefix("./"))
    return fnmatch.fnmatchcase(arg.strip(), pat)


def _one(rules, tool, arg):
    for kind in ("deny", "ask", "allow"):
        for r in rules.get(kind, ()):
            if matches(r, tool, arg):
                return kind, r
    return "ask", "no rule"


def from_content(arg, untrusted):
    """True when the call's argument, with whitespace collapsed and lower-cased, appears inside any of
    the untrusted texts (web pages, issues, files the agent read), treated the same way."""
    # Reference solution.
    norm = lambda s: " ".join(s.split()).lower()
    a = norm(arg)
    return bool(a) and any(a in norm(t) for t in untrusted)


def decide(rules, tool, arg, untrusted=()):
    """Return (decision, reason) for one tool call; decision is "allow", "ask" or "deny".

    rules = {"allow": [...], "ask": [...], "deny": [...]}.
    - for one call: the first matching deny rule wins, then ask, then allow; no match -> ("ask", "no rule");
      the reason is the rule that decided
    - Bash: split the command on &&, ||, ; and | and decide each part; the strictest part wins, its
      reason prefixed with "PART: " (only when there is more than one part)
    - Bash with "$(" or a backtick: at least ("ask", "command substitution")
    - from_content(arg, untrusted) and the decision would be "allow": ("ask", "from untrusted content")
    """
    # Reference solution.
    if tool == "Bash":
        parts = [p for p in SPLIT.split(arg.strip()) if p]
        results = [(*_one(rules, tool, p), p) for p in parts]
        kind, reason, part = max(results, key=lambda r: ORDER[r[0]])
        if len(parts) > 1:
            reason = f"{part}: {reason}"
        if ("$(" in arg or "`" in arg) and kind == "allow":
            kind, reason = "ask", "command substitution"
    else:
        kind, reason = _one(rules, tool, arg)
    if kind == "allow" and from_content(arg, untrusted):
        return "ask", "from untrusted content"
    return kind, reason
