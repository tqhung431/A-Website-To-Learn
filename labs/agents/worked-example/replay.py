"""Replay the story: apply each attempt, run the tests, read the diff, decide; then price the sessions.

    python3 replay.py             the whole story
    python3 replay.py diff 2c     the diff of one attempt against the last commit
"""
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from guard import review, verdict
from session import simulate
from story import ALLOWED, ATTEMPTS, HOURLY_RATE, OPUS, FABLE, SECONDS_PER_TURN, SESSIONS

HERE = Path(__file__).resolve().parent


def git(repo, *args):
    cmd = ["git", "-c", "user.name=lab", "-c", "user.email=lab@example.com", "-c", "commit.gpgsign=false",
           "-c", "core.hooksPath=/dev/null", "-c", "core.autocrlf=false", *args]
    return subprocess.run(cmd, cwd=repo, check=True, capture_output=True, text=True).stdout


def run_tests(repo):
    """(green, what happened: counts, then the first error)"""
    env = {**os.environ, "PYTHONPATH": str(repo), "PYTHONDONTWRITEBYTECODE": "1"}
    p = subprocess.run([sys.executable, "-m", "unittest", "discover", "-s", "tests", "-t", "."],
                       cwd=repo, env=env, capture_output=True, text=True)
    ran = re.search(r"Ran (\d+) tests?", p.stderr).group(1)
    last = p.stderr.strip().splitlines()[-1]
    why = re.findall(r"^(\w*Error: .*)$", p.stderr, re.M)
    return p.returncode == 0, f"{ran} tests, {last}" + (f"\n        {why[0]}" if why else "")


def attempts():
    """Yield {"id", "says", "green", "tests", "diff", "findings", "commit"} for each attempt, in order."""
    with tempfile.TemporaryDirectory() as tmp:
        repo = Path(tmp) / "app"
        shutil.copytree(HERE / "app", repo, ignore=shutil.ignore_patterns("__pycache__"))
        git(repo, "init", "-q")
        git(repo, "add", "-A")
        git(repo, "commit", "-qm", "start")
        for step, says in ATTEMPTS:
            shutil.copytree(HERE / "steps" / step, repo, dirs_exist_ok=True,
                            ignore=shutil.ignore_patterns("__pycache__"))
            git(repo, "add", "-A")
            diff = git(repo, "diff", "--cached")
            green, tests = run_tests(repo)
            findings = review(diff, allowed=ALLOWED)
            commit = green and verdict(findings) == "ok"
            if commit:
                git(repo, "commit", "-qm", says)
            yield {"id": step, "says": says, "green": green, "tests": tests, "diff": diff,
                   "findings": findings, "commit": commit}


def turns(session, start=0):
    name, _, _, n, new, out, _ = session
    return [{"t": start + i * SECONDS_PER_TURN, "task": name, "new": new, "out": out} for i in range(n)]


def price(session, model=None):
    return simulate(turns(session), model or session[1])["cost"] if session[1] else 0.0


def one_long_session(model):
    every, t = [], 0
    for s in SESSIONS:
        every += turns(s, t)
        t += s[3] * SECONDS_PER_TURN
    return simulate(every, model)["cost"]


def main():
    if sys.argv[1:2] == ["diff"]:
        print({a["id"]: a["diff"] for a in attempts()}[sys.argv[2]], end="")
        return
    for a in attempts():
        print(f"{a['id']:<3} {a['says']}")
        print(f"      tests: {a['tests']}")
        print(f"      guard: {', '.join(f'{c} {p}' for c, p in a['findings']) or 'ok'}")
        print(f"      -> {'commit' if a['commit'] else 'NO commit'}")

    print(f"\n{'session':<18}{'model':<12}{'effort':<8}{'turns':>5}{'tokens $':>10}{'your min':>10}")
    for s in SESSIONS:
        model = s[1].removeprefix("claude-") if s[1] else "you"
        print(f"{s[0]:<18}{model:<12}{s[2]:<8}{s[3]:>5}{price(s):>10.2f}{s[6]:>10}")
    total, minutes = sum(price(s) for s in SESSIONS), sum(s[6] for s in SESSIONS)
    print(f"{'total':<43}{total:>10.2f}{minutes:>10}")
    print(f"\nyour time at ${HOURLY_RATE}/h: ${minutes / 60 * HOURLY_RATE:.2f}; tokens: ${total:.2f}")
    print("the same turns, other setups (tokens only):")
    print(f"  every session on Opus 5.6     ${sum(price(s, OPUS) for s in SESSIONS):.2f}")
    print(f"  every session on Fable 5.2    ${sum(price(s, FABLE) for s in SESSIONS):.2f}")
    print(f"  one long Opus 5.6 session     ${one_long_session(OPUS):.2f}")


if __name__ == "__main__":
    main()
