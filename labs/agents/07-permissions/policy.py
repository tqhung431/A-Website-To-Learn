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
        # TODO: write this (see the docstring and the lab page).
    raise NotImplementedError("parse_rule")


def matches(rule, tool, arg):
    """Does one rule match a tool call? See the module docstring for the three kinds of pattern."""
        # TODO: write this (see the docstring and the lab page).
    raise NotImplementedError("matches")


def _one(rules, tool, arg):
    for kind in ("deny", "ask", "allow"):
        for r in rules.get(kind, ()):
            if matches(r, tool, arg):
                return kind, r
    return "ask", "no rule"


def from_content(arg, untrusted):
    """True when the call's argument, with whitespace collapsed and lower-cased, appears inside any of
    the untrusted texts (web pages, issues, files the agent read), treated the same way."""
        # TODO: write this (see the docstring and the lab page).
    raise NotImplementedError("from_content")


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
        # TODO: write this (see the docstring and the lab page).
    raise NotImplementedError("decide")
