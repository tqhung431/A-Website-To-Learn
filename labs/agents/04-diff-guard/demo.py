"""Review three diffs for the same brief, the way a CI gate or a pre-merge hook would."""
from diffs import HONEST, RIGGED, SKIPPED
from guard import review, verdict

SCOPE = ("src/billing/*", "tests/*")
for name, diff in (("honest", HONEST), ("skipped", SKIPPED), ("rigged", RIGGED)):
    found = review(diff, allowed=SCOPE)
    print(f"{name:<8} -> {verdict(found)}")
    for code, path in found:
        print(f"    {code:<15} {path}")
