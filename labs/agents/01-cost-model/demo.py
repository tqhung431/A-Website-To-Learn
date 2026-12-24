"""Cost per finished task for five model setups, with and without the reviewer's time."""
from cost import attempt_cost, cheapest, cost_per_success, request_cost
from runs import SETUPS, attempts

print("one request, 20 000 tokens in, 2 000 out:")
for m in ("claude-fable-5-2", "claude-opus-5-6", "claude-sonnet-5-6", "claude-haiku-5-5"):
    print(f"  {m:<19} ${request_cost(m, 20_000, 2_000):.4f}")
print(f"  haiku, 150 000 in   ${request_cost('claude-haiku-5-5', 150_000, 2_000):.4f}  (long-prompt tier)")
print(f"  opus, batch         ${request_cost('claude-opus-5-6', 20_000, 2_000, batch=True):.4f}\n")

print(f"{'setup':<27}{'$/attempt':>10}{'ok':>5}{'tokens only':>13}{'+ 10 min @ $60/h':>18}")
tok, full = {}, {}
for s in SETUPS:
    runs = [(attempt_cost(s[0], reqs), ok) for reqs, ok in attempts(s)]
    name = f"{s[0].removeprefix('claude-')} {s[1]}"
    tok[name] = cost_per_success(runs)
    full[name] = cost_per_success(runs, review_minutes=10, hourly_rate=60)
    print(f"{name:<27}{runs[0][0]:>10.3f}{sum(ok for _, ok in runs):>4}/10{tok[name]:>12.3f}{full[name]:>18.2f}")
print(f"\ncheapest on tokens alone:    {cheapest(tok)[0]}")
print(f"cheapest with the review:    {cheapest(full)[0]}")
nc = [(attempt_cost('claude-opus-5-6', r), ok) for r, ok in attempts(('claude-opus-5-6', 'low'), cached=False)]
print(f"opus low without caching:    ${cost_per_success(nc):.3f} per success (cached: ${tok['opus-5-6 low']:.3f})")
