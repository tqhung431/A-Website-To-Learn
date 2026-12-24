"""Run three scripted sessions through your loop and print what happened."""
from agent import run_agent
from fake import ScriptedModel, repo_tools
from scripts import BUGGY, fix_the_bug, stuck, wanders

SONNET = (2.00, 10.00)   # Claude Sonnet 5.6: $ per 1M input tokens, $ per 1M output tokens

for name, script, kw in (("fix the bug", fix_the_bug, {}),
                         ("stuck", stuck, {}),
                         ("wanders", wanders, {"max_turns": 6})):
    tools, files = repo_tools(dict(BUGGY))
    res = run_agent("test_add fails, fix add() in calc.py", ScriptedModel(script()), tools, price=SONNET, **kw)
    print(f"== {name}: {res.status} after {res.turns} turns, ${res.cost:.4f}")
    for m in res.messages[1:]:
        if m["role"] == "assistant":
            call = f"  -> {m['tool']}({', '.join(f'{k}={v!r}' for k, v in m['args'].items())})" if m["tool"] else ""
            print(f"  model: {m['content']}{call}")
        else:
            print(f"  tool:  {m['content'].splitlines()[0]}")
    print()
