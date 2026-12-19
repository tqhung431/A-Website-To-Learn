"""Given: what goes wrong with a lease, and what fencing tokens fix."""
from sim import run

cases = [
    ("A cut off from the store 20 s, no expiry check",
     {"check_expiry": False, "fencing": False, "partition": (5, 25)}),
    ("same, A stops when its lease runs out", {"fencing": False, "partition": (5, 25)}),
    ("A frozen 15 s between check and write", {"fencing": False, "pause": (5.15, 20)}),
    ("same + fencing tokens", {"pause": (5.15, 20)}),
    ("A's clock 25 % slow, cut off 20 s", {"fencing": False, "partition": (5, 25), "a_clock": 0.75}),
    ("same, allowing for 25 % drift", {"fencing": False, "partition": (5, 25), "a_clock": 0.75,
                                       "max_drift": 0.25}),
]
print(f"{'':48s} writes A  writes B  stale  rejected  tokens")
for name, kw in cases:
    r = run(**kw)
    print(f"{name:48s} {r['A']:8d}  {r['B']:8d}  {r['stale']:5d}  {r['rejected']:8d}  {r['tokens']:6d}")
