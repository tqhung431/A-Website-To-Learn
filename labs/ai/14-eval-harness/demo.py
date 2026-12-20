"""Score three prompt versions and decide which one may ship."""
from cases import ANSWERS, CASES
from evals import compare, run, should_ship, summary

results = {v: run(a, CASES) for v, a in ANSWERS.items()}
cats = list(dict.fromkeys(c["category"] for c in CASES))
print(f"{len(CASES)} cases\n")
print(f"  {'category':<18}" + "".join(f"{v:>7}" for v in results))
for cat in cats:
    print(f"  {cat:<18}" + "".join(f"{summary(r, CASES)['by_category'][cat]:7.0%}" for r in results.values()))
print(f"  {'overall':<18}" + "".join(f"{summary(r, CASES)['overall']:7.0%}" for r in results.values()))
for old, new in (("v1", "v2"), ("v1", "v3")):
    reg, fix = compare(results[old], results[new])
    print(f"\n{old} -> {new}: fixes {', '.join(fix) or '-'}; regressions {', '.join(reg) or '-'}")
    for i in reg:
        print(f"    {i}: {'; '.join(results[new][i])}")
    print(f"  ship {new}? {'yes' if should_ship(results[old], results[new], CASES) else 'no'}")
