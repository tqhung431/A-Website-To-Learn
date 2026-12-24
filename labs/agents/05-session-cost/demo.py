"""One day of agent work on Claude Opus 5.6, replayed with five ways of running the session."""
from day import workday
from session import simulate

M = "claude-opus-5-6"
turns = workday()
cases = [
    ("one long session", {}),
    ("/clear between tasks", {"clear_between_tasks": True}),
    ("1-hour cache", {"ttl": "1h"}),
    ("/clear + 1-hour cache", {"clear_between_tasks": True, "ttl": "1h"}),
    ("auto-compact at 150K", {"compact_at": 150_000}),
]
print(f"{len(turns)} turns, model {M}\n")
print(f"{'strategy':<24}{'total':>8}{'bugfix':>9}{'feature':>9}{'docs':>8}{'requests':>10}{'cache hit':>11}")
for name, kw in cases:
    r = simulate(turns, M, **kw)
    bt = r["by_task"]
    extra = f"  ({r['compactions']} compaction)" if r["compactions"] else ""
    print(f"{name:<24}{r['cost']:>8.2f}{bt['bugfix']:>9.2f}{bt['feature']:>9.2f}{bt['docs']:>8.2f}"
          f"{r['requests']:>10}{r['hit_rate']:>10.0%}{extra}")
spread = [dict(x, t=i * 400) for i, x in enumerate(turns)]
cold = simulate(spread, M)
print(f"\nthe same turns 400 s apart (every request misses the 5-minute cache): ${cold['cost']:.2f}, "
      f"hit rate {cold['hit_rate']:.0%}")
