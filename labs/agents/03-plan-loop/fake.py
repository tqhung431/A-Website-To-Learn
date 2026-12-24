"""A scripted agent for the plan loop. (Given.)

attempt(step, context) plays back the next scripted outcome for that step: True when the step's check
passes after this attempt, False when it fails. It also says what the attempt cost in tokens: every
attempt re-sends the whole context, so an attempt in a long context costs more.
"""

BASE_TOKENS = 8_000       # system prompt, CLAUDE.md, tool definitions
PER_MESSAGE = 3_000       # each message already in the context


class ScriptedAgent:
    def __init__(self, script):
        self.script = {k: list(v) for k, v in script.items()}
        self.calls = []

    def attempt(self, step, context):
        self.calls.append((step, len(context)))
        if not self.script.get(step):
            raise RuntimeError(f"no scripted outcome left for step {step!r}")
        ok = self.script[step].pop(0)
        tokens = BASE_TOKENS + PER_MESSAGE * len(context)
        error = "" if ok else f"check for '{step}' failed"
        return ok, error, tokens
