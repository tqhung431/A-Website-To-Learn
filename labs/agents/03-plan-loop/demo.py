"""One task, "add CSV export", as five steps: the same scripted agent in one long session and with a
fresh session per step."""
from fake import ScriptedAgent
from plan import run_plan

BRIEF = "Add CSV export to the orders page. Done when `make test` passes. See SPEC.md."
STEPS = ["schema", "writer", "endpoint", "button", "docs"]
SCRIPT = {"schema": [True], "writer": [False, True], "endpoint": [False, False, False, True],
          "button": [True], "docs": [True]}

for fresh in (False, True):
    rep = run_plan(BRIEF, STEPS, ScriptedAgent(SCRIPT), fresh_per_step=fresh)
    print(f"== {'fresh session per step' if fresh else 'one long session'}")
    for line in rep.log:
        print("  " + line)
    print(f"  {rep.status}: {len(rep.commits)} commits, {rep.attempts} attempts, {rep.tokens:,} input tokens\n")

hard = dict(SCRIPT, endpoint=[False] * 4)
rep = run_plan(BRIEF, STEPS, ScriptedAgent(hard))
print("== the endpoint step never passes")
for line in rep.log:
    print("  " + line)
print(f"  {rep.status} on '{rep.stuck_on}' after {len(rep.commits)} commits: {', '.join(rep.commits)}")
