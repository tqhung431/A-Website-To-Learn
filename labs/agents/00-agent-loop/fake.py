"""A scripted stand-in for an LLM, and a tiny in-memory repo for its tools to work on.

A real agent sends the conversation to a model API and gets back either text (the model is done)
or a tool call. ScriptedModel plays back a fixed list of replies instead, so the lab runs offline,
costs nothing and gives the same result every time. (Given: you don't edit this file.)
"""
from dataclasses import dataclass, field


@dataclass
class Reply:
    text: str = ""                  # what the model says
    tool: str | None = None         # a tool call, or None when the model has finished
    args: dict = field(default_factory=dict)
    input_tokens: int = 0           # what the API would bill for this request
    output_tokens: int = 0


class ScriptedModel:
    """Returns the scripted replies in order. Records every conversation it was shown."""

    def __init__(self, replies):
        self.replies = list(replies)
        self.seen = []

    def step(self, messages):
        self.seen.append([dict(m) for m in messages])
        if not self.replies:
            raise RuntimeError("the script ran out of replies: the agent loop called the model too often")
        return self.replies.pop(0)


def repo_tools(files):
    """Tools over a dict {path: text}: read_file, edit_file, run_tests. Returns (tools, files)."""

    def read_file(path):
        return files[path]                       # KeyError for a missing file, like a real tool would fail

    def edit_file(path, old, new):
        if files[path].count(old) != 1:
            raise ValueError(f"'{old}' must occur exactly once in {path}")
        files[path] = files[path].replace(old, new)
        return f"edited {path}"

    def run_tests():
        ok = "return a + b" in files["calc.py"]
        return "1 passed" if ok else "FAILED test_add: assert add(2, 3) == 5 (got -1)"

    return {"read_file": read_file, "edit_file": edit_file, "run_tests": run_tests}, files
