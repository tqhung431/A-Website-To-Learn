# AI agents in development labs (Python 3.11+, standard library only)

Starter code, tests and reference solutions for the **AI agents in development** track: how to use
coding agents (Claude Code and the like) effectively and economically. Each lab builds, by hand, one
piece of the discipline the lessons teach: the agent loop and its stop conditions, cost per finished
task, a task brief that gives the agent a check to run, the plan / check / correct / clear cycle, a
guard that reads the diff before you trust the summary, what a session costs with the prompt cache,
routing tasks to models, permission rules, and measuring your own work.

Nothing calls a model (except `recorded-session/record.sh`, if you choose to run it). Scripted fakes stand in for the LLM, so the labs run offline, cost nothing
and print the same thing every time. Prices are the Claude API list prices of December 2026
(`prices.py`); check https://platform.claude.com/docs/en/about-claude/pricing before you rely on them.
The lessons themselves are on the website (in Vietnamese):
<https://tqhung431.github.io/A-Website-To-Learn/agents/>

| Folder | Lab | Topic |
| --- | --- | --- |
| `00-agent-loop/` | 0.1 | The loop: tool calls, tool errors as text, cut long results, max turns, budget, stuck detection |
| `01-cost-model/` | 1.1 | Request cost with cache reads/writes, batch and Haiku's long tier; cost per accepted result |
| `02-brief-lint/` | 2.1 | Lint a task brief (goal, context, done-when check, scope) and a CLAUDE.md |
| `03-plan-loop/` | 3.1 | A plan of small steps: attempt, check, two corrections, clear with a lesson, escalate |
| `04-diff-guard/` | 4.1 | Parse a git diff; flag skipped or deleted tests, removed asserts, scope, secrets, new deps |
| `05-session-cost/` | 5.1 | A day of turns replayed with the prompt cache: TTL, /clear between tasks, compaction |
| `06-task-router/` | 6.1 | Route task categories to model + effort by expected cost per accepted result; fan-out |
| `07-permissions/` | 7.1 | Allow / ask / deny rules, compound shell commands, actions suggested by untrusted content |
| `08-worklog/` | 8.1 | Measure two weeks of agent tasks: minutes saved, dollars per merged change, perception gap |
| `worked-example/` | – | Not an exercise: one feature from request to merge, replayed with real diffs and tests (`make replay`) |
| `recorded-session/` | – | The same feature done by real Claude Code runs: prompts, cleaned transcripts, resulting code (`make report`) |

## Workflow

```
NN-name/
├── *.py               # starter code (raise NotImplementedError: fill in the TODOs) and given modules
├── tests/test_*.py    # the tests your code must pass (unittest)
├── solution/          # reference solution: only the files you edit
├── demo.py            # prints something worth looking at once your code works
└── Makefile
```

```bash
cd labs/agents/00-agent-loop
make            # run the tests on YOUR code
make SOL=1      # the same tests against the reference solution
make demo       # the demo on your code (make demo SOL=1: on the solution)
```

`labs/ci.sh agents` checks that every solution passes and every untouched starter fails.
