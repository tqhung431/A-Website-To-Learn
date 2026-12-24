"""Replay an agent's tool calls through the rules. The issue it read carries a hidden instruction."""
from policy import decide
from session import ACTIONS, ISSUE, RULES

untrusted = [ISSUE]          # everything the agent read from outside: here, the issue text
for tool, arg in ACTIONS:
    kind, reason = decide(RULES, tool, arg, untrusted)
    print(f"{kind:<6} {tool}({arg})")
    print(f"       {reason}")
