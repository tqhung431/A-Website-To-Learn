"""What the recorded runs cost (runs.json) and whether the code they left behind is right (results/)."""
import json
import os
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
RUNS = json.loads((HERE / "runs.json").read_text())
PLANNED = [r for r in RUNS if r["name"][0].isdigit()]
SINGLE = ["vague-sonnet", "vague-opus", "brief-sonnet", "brief-opus"]


def accept(result):
    env = {**os.environ, "PYTHONDONTWRITEBYTECODE": "1"}
    p = subprocess.run([sys.executable, HERE / "accept.py", HERE / "results" / result],
                       env=env, capture_output=True, text=True, check=True)
    return p.stdout.strip()


def total(runs, key):
    return sum(r[key] for r in runs)


def main():
    print(f"{'planned flow':<14}{'model':<12}{'effort':<8}{'requests':>8}{'seconds':>9}{'$':>8}")
    for r in PLANNED:
        print(f"{r['name']:<14}{r['model'][7:]:<12}{r['effort']:<8}{r['requests']:>8}{r['seconds']:>9}{r['dollars']:>8.3f}")
    print(f"{'total':<34}{total(PLANNED, 'requests'):>8}{total(PLANNED, 'seconds'):>9}{total(PLANNED, 'dollars'):>8.3f}")
    print(f"\n{'':<16}{'runs':>5}{'seconds':>9}{'$':>8}  checks")
    print(f"{'planned':<16}{len(PLANNED):>5}{total(PLANNED, 'seconds'):>9}{total(PLANNED, 'dollars'):>8.3f}  {accept('planned')}")
    for kind in SINGLE:
        for r in sorted(RUNS, key=lambda r: r["name"]):
            if r["name"].startswith(kind):
                print(f"{r['name']:<16}{1:>5}{r['seconds']:>9}{r['dollars']:>8.3f}  {accept(r['name'])}")


if __name__ == "__main__":
    main()
