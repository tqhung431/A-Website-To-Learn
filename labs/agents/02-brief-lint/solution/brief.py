"""A linter for the brief you hand an agent, and for CLAUDE.md.

A brief is markdown with "## " sections. The sections that matter:
    ## Goal          what should be true when the work is done, in a few sentences
    ## Context       what the agent can't see from the repo: files to start from, decisions, symptoms
    ## Done when     the check that says it worked: a command in backticks, e.g. `make test`
    ## Out of scope  what not to touch
    ## Constraints   (optional) libraries, style, budget
"""
import re

REQUIRED = ("Goal", "Context", "Done when", "Out of scope")
VAGUE = ("fix the bug", "make it better", "clean up", "improve", "as needed", "etc", "and so on", "somehow")
MAX_GOAL_SENTENCES = 3
MAX_WORDS = 400
PATH = re.compile(r"[\w./-]+/[\w.-]+|\b[\w-]+\.(py|ts|js|c|h|cpp|rs|go|md|json|yaml|toml)\b")
COMMAND = re.compile(r"`[^`]+`")


def sections(text):
    """{heading: body} for every "## heading" line; body is the text up to the next "## ", stripped.
    Text before the first heading is ignored."""
    # Reference solution.
    out, name, buf = {}, None, []
    for line in text.splitlines():
        if line.startswith("## "):
            if name is not None:
                out[name] = "\n".join(buf).strip()
            name, buf = line[3:].strip(), []
        elif name is not None:
            buf.append(line)
    if name is not None:
        out[name] = "\n".join(buf).strip()
    return out


def lint_brief(text):
    """Return a list of (code, detail) problems, in this order:

    - ("missing", section)  for each REQUIRED section that is absent or empty, in REQUIRED order
    - ("goal-too-long", n)  the Goal has more than MAX_GOAL_SENTENCES sentences (count ". ", "! ", "? "
                            and a final ".", "!" or "?"; a Goal without end punctuation is 1 sentence)
    - ("no-check", "")      Done when has no `command` in backticks
    - ("no-path", "")       Context names no file or folder (see PATH)
    - ("vague", phrase)     for each VAGUE phrase in the Goal or Done when, as a whole word or phrase,
                            case-insensitive, in VAGUE order
    - ("too-long", words)   the whole brief is over MAX_WORDS words (split on whitespace)
    Checks on a section are skipped when that section is missing.
    """
    # Reference solution.
    s = sections(text)
    out = [("missing", r) for r in REQUIRED if not s.get(r)]
    goal, done, ctx = s.get("Goal", ""), s.get("Done when", ""), s.get("Context", "")
    if goal:
        n = len(re.findall(r"[.!?](\s|$)", goal)) or 1
        if n > MAX_GOAL_SENTENCES:
            out.append(("goal-too-long", n))
    if done and not COMMAND.search(done):
        out.append(("no-check", ""))
    if ctx and not PATH.search(ctx):
        out.append(("no-path", ""))
    hay = f"{goal}\n{done}".lower()
    out += [("vague", v) for v in VAGUE if re.search(rf"\b{re.escape(v)}\b", hay)]
    words = len(text.split())
    if words > MAX_WORDS:
        out.append(("too-long", words))
    return out


def lint_claude_md(text, max_lines=200):
    """Problems in a CLAUDE.md, as (code, detail):

    - ("too-long", n)       more than max_lines lines
    - ("no-commands", "")   no line inside a ``` block and no line starting with "- " that contains a
                            `backticked` command: the file never says how to build or test
    - ("shouting", line_no) for each line (1-based) with "IMPORTANT", "MUST", "NEVER" or "ALWAYS" in
                            capitals as a word: emphasis does not make a rule a rule (use a hook)
    - ("describes-repo", line_no) for each line that starts (after "- " or "# ") with "The project",
                            "This project", "The codebase" or "src/ contains": the agent reads the repo
    """
    # Reference solution.
    lines = text.splitlines()
    out = []
    if len(lines) > max_lines:
        out.append(("too-long", len(lines)))
    in_code = has_cmd = False
    for line in lines:
        if line.startswith("```"):
            in_code = not in_code
            continue
        if in_code and line.strip() or line.startswith("- ") and COMMAND.search(line):
            has_cmd = True
    if not has_cmd:
        out.append(("no-commands", ""))
    for i, line in enumerate(lines, 1):
        if re.search(r"\b(IMPORTANT|MUST|NEVER|ALWAYS)\b", line):
            out.append(("shouting", i))
    for i, line in enumerate(lines, 1):
        bare = re.sub(r"^(- |#+ )", "", line)
        if bare.startswith(("The project", "This project", "The codebase", "src/ contains")):
            out.append(("describes-repo", i))
    return out
