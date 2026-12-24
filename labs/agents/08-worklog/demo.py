"""Two weeks of agent work: what it saved, what it cost, and how it felt."""
from log import records
from worklog import advice, perception_gap, summarize

rs = records()
s = summarize(rs)
print(f"{'category':<14}{'tasks':>6}{'merged':>8}{'$':>7}{'$/merged':>10}{'your min':>10}{'saved min':>11}")
for cat, g in s.items():
    per = f"{g['dollars_per_merged']:.2f}" if g["dollars_per_merged"] is not None else "-"
    print(f"{cat:<14}{g['n']:>6}{g['merged']:>5}/{g['n']:<2}{g['dollars']:>7.2f}{per:>10}{g['human']:>10}{g['saved']:>11}")
dollars = sum(r["dollars"] for r in rs)
print(f"{'all':<14}{len(rs):>6}{'':>8}{dollars:>7.2f}{'':>10}{sum(r['human'] for r in rs):>10}"
      f"{sum(g['saved'] for g in s.values()):>11}")
felt, real = perception_gap(rs)
print(f"\nfelt faster: {felt:.0%} of tasks; were faster: {real:.0%}")
lb = [r for r in rs if r["category"] == "legacy-bug"]
f2, r2 = perception_gap(lb)
print(f"legacy-bug:  felt faster {f2:.0%}, were faster {r2:.0%}\n")
for cat, text in advice(s):
    print(f"{cat}: {text}")
