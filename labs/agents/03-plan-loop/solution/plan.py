"""One task as a plan of small steps: attempt, check, correct, clear, commit or escalate."""
from dataclasses import dataclass, field


@dataclass
class Report:
    status: str = "done"                         # "done", or "escalate" when a step could not be finished
    stuck_on: str = ""                           # the step that was escalated to a person
    commits: list = field(default_factory=list)  # one entry per finished step, in order
    log: list = field(default_factory=list)      # human-readable lines, see run_plan
    tokens: int = 0                              # sum over all attempts
    attempts: int = 0


def run_plan(brief, steps, agent, *, max_fixes=2, fresh_per_step=False):
    """Work through `steps` (names) in order with `agent` and return a Report.

    The context is a list of strings that starts as [brief]. For each step:
      - if fresh_per_step: start the step from [brief, "done: a, b"] (the steps finished so far,
        comma-separated; "done: -" before the first) instead of the long context: the progress-file
        pattern, one fresh session per step
      - attempt: ok, error, tokens = agent.attempt(step, context); add tokens and count the attempt
      - ok: commit (append the step name to commits), log "STEP: ok -> commit", append
        "STEP: done" to the context, go to the next step
      - failed, fewer than max_fixes corrections so far on this step: log "STEP: FAIL -> correction N"
        (N from 1), append the error to the context and attempt again
      - failed after max_fixes corrections: log "STEP: FAIL -> clear", replace the context with
        [brief, "done: ..." as above, "lesson: " + error] and attempt ONE more time; if that also
        fails, log "STEP: FAIL -> escalate", set status "escalate" and stuck_on, and stop: never go on
        to the next step while this one is red, and never commit a red step
      - a step finished after the clear logs "STEP: ok -> commit" like any other
    """
    # Reference solution.
    rep = Report()
    ctx = [brief]

    def progress():
        return "done: " + (", ".join(rep.commits) or "-")

    for step in steps:
        if fresh_per_step:
            ctx = [brief, progress()]
        fixes, cleared = 0, False
        while True:
            ok, error, tokens = agent.attempt(step, ctx)
            rep.tokens += tokens
            rep.attempts += 1
            if ok:
                rep.commits.append(step)
                rep.log.append(f"{step}: ok -> commit")
                ctx.append(f"{step}: done")
                break
            if cleared:
                rep.log.append(f"{step}: FAIL -> escalate")
                rep.status, rep.stuck_on = "escalate", step
                return rep
            if fixes < max_fixes:
                fixes += 1
                rep.log.append(f"{step}: FAIL -> correction {fixes}")
                ctx.append(error)
            else:
                rep.log.append(f"{step}: FAIL -> clear")
                ctx = [brief, progress(), "lesson: " + error]
                cleared = True
    return rep
