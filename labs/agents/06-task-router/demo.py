"""Route five task categories, then price one job done by one agent and by a lead with workers."""
from router import fanout_cost, route, single_agent_cost, wall_minutes
from table import TABLE

print(f"{'category':<26}{'setup (success >= 70%)':<32}{'$ per accepted':>14}")
for cat in TABLE:
    setup, c = route(TABLE, cat)
    name = f"{setup[0].removeprefix('claude-')} {setup[1]}" if setup else "-"
    print(f"{cat:<26}{name:<32}{c:>14.2f}")
setup, _ = route(TABLE, "design a migration plan", min_success=0.9)
print(f"design plan at 90% bar      {setup or 'no setup qualifies: plan it yourself, or split the task'}\n")

N = 40   # check 40 doc pages for code examples that no longer compile
job = dict(per_item=6_000, out_per_item=400)
one = single_agent_cost("claude-opus-5-6", N, base=15_000, **job)
fan_h = fanout_cost("claude-opus-5-6", "claude-haiku-5-5", N, lead_base=15_000, worker_base=8_000, lead_out=2_000, **job)
fan_o = fanout_cost("claude-opus-5-6", "claude-opus-5-6", N, lead_base=15_000, worker_base=8_000, lead_out=2_000, **job)
print(f"{N} pages to check:")
print(f"  one Opus agent, one long context   ${one:6.2f}   {wall_minutes(N, minutes_per_item=1.5):5.0f} min")
print(f"  Opus lead + {N} Opus workers        ${fan_o:6.2f}   {wall_minutes(N, minutes_per_item=1.5, parallel=8, lead_minutes=3):5.0f} min")
print(f"  Opus lead + {N} Haiku workers       ${fan_h:6.2f}   {wall_minutes(N, minutes_per_item=1.5, parallel=8, lead_minutes=3):5.0f} min")
few = single_agent_cost("claude-opus-5-6", 3, base=15_000, **job)
few_f = fanout_cost("claude-opus-5-6", "claude-opus-5-6", 3, lead_base=15_000, worker_base=8_000, lead_out=2_000, **job)
few_h = fanout_cost("claude-opus-5-6", "claude-haiku-5-5", 3, lead_base=15_000, worker_base=8_000, lead_out=2_000, **job)
print(f"3 pages: one agent ${few:.3f}, lead + 3 Opus workers ${few_f:.3f}, lead + 3 Haiku workers ${few_h:.3f}")
