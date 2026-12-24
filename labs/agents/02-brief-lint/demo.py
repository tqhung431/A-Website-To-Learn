"""Lint three briefs for the same job and two CLAUDE.md files."""
from brief import lint_brief, lint_claude_md
from briefs import BETTER, CLAUDE_MD_BAD, CLAUDE_MD_GOOD, RAMBLING, VAGUE

for name, text in (("vague", VAGUE), ("rambling", RAMBLING), ("better", BETTER)):
    found = lint_brief(text)
    print(f"brief '{name}': {len(found)} problem(s)")
    for code, detail in found:
        print(f"  {code:<14} {detail}")
for name, text in (("CLAUDE.md (bad)", CLAUDE_MD_BAD), ("CLAUDE.md (good)", CLAUDE_MD_GOOD)):
    found = lint_claude_md(text)
    print(f"{name}: {len(found)} problem(s)")
    for code, detail in found:
        print(f"  {code:<14} {detail}")
