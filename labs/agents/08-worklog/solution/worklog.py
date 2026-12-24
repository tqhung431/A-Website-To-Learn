"""Measure your own agent use: where it saves time, where it costs time, and what it costs."""


def saved_minutes(r):
    """Minutes this task saved: estimate - human for a merged task; -human for one that was not merged
    (all the time spent on it was lost)."""
    # Reference solution.
    return r["estimate"] - r["human"] if r["merged"] else -r["human"]


def summarize(records, key="category"):
    """{group: stats} grouped by r[key], groups in first-seen order. stats:
    n, merged (count), merge_rate, dollars (sum), dollars_per_merged (dollars / merged, or None when
    nothing merged), human (sum of minutes), saved (sum of saved_minutes)."""
    # Reference solution.
    out = {}
    for r in records:
        g = out.setdefault(r[key], {"n": 0, "merged": 0, "dollars": 0.0, "human": 0, "saved": 0})
        g["n"] += 1
        g["merged"] += r["merged"]
        g["dollars"] += r["dollars"]
        g["human"] += r["human"]
        g["saved"] += saved_minutes(r)
    for g in out.values():
        g["merge_rate"] = g["merged"] / g["n"]
        g["dollars_per_merged"] = g["dollars"] / g["merged"] if g["merged"] else None
    return out


def perception_gap(records):
    """(share of tasks that felt faster, share that were faster: saved_minutes > 0)."""
    # Reference solution.
    n = len(records)
    return sum(r["felt_faster"] for r in records) / n, sum(saved_minutes(r) > 0 for r in records) / n


def advice(summary, *, min_merge_rate=0.75):
    """A list of (group, text) for the groups that need a change, in summary order:
    - saved < 0: "slower than by hand: do it yourself, or split it into tasks with a check"
    - otherwise, merge_rate < min_merge_rate: "too many abandoned: write a better brief or use a stronger setup"
    Groups with neither problem are left out."""
    # Reference solution.
    out = []
    for g, s in summary.items():
        if s["saved"] < 0:
            out.append((g, "slower than by hand: do it yourself, or split it into tasks with a check"))
        elif s["merge_rate"] < min_merge_rate:
            out.append((g, "too many abandoned: write a better brief or use a stronger setup"))
    return out
