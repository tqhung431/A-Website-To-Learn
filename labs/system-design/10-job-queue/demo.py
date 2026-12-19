"""Given: 200 jobs of 5–45 s each, 10 workers, in five situations."""
from sim import simulate

cases = [
    ("visibility 60 s", {"visibility_timeout": 60}),
    ("visibility 30 s (shorter than some jobs)", {"visibility_timeout": 30}),
    ("visibility 30 s + heartbeat", {"visibility_timeout": 30, "heartbeat": True}),
    ("+ 20 % of runs crash", {"visibility_timeout": 30, "heartbeat": True, "crash_rate": 0.2}),
    ("+ 3 poison jobs", {"visibility_timeout": 30, "heartbeat": True, "poison": 3}),
]
print(f"{'':42s} done  runs  dup  stale  crash  dead  time")
for name, kw in cases:
    r = simulate(jobs=200, **kw)
    print(f"{name:42s} {r['done']:4d}  {r['executions']:4d}  {r['duplicates']:3d}  "
          f"{r['stale_deletes']:5d}  {r['crashes']:5d}  {r['dead']:4d}  {r['seconds']:4d} s")
