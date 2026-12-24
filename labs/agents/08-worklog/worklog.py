"""Measure your own agent use: where it saves time, where it costs time, and what it costs."""


def saved_minutes(r):
    """Minutes this task saved: estimate - human for a merged task; -human for one that was not merged
    (all the time spent on it was lost)."""
        # TODO: write this (see the docstring and the lab page).
    raise NotImplementedError("saved_minutes")


def summarize(records, key="category"):
    """{group: stats} grouped by r[key], groups in first-seen order. stats:
    n, merged (count), merge_rate, dollars (sum), dollars_per_merged (dollars / merged, or None when
    nothing merged), human (sum of minutes), saved (sum of saved_minutes)."""
        # TODO: write this (see the docstring and the lab page).
    raise NotImplementedError("summarize")


def perception_gap(records):
    """(share of tasks that felt faster, share that were faster: saved_minutes > 0)."""
        # TODO: write this (see the docstring and the lab page).
    raise NotImplementedError("perception_gap")


def advice(summary, *, min_merge_rate=0.75):
    """A list of (group, text) for the groups that need a change, in summary order:
    - saved < 0: "slower than by hand: do it yourself, or split it into tasks with a check"
    - otherwise, merge_rate < min_merge_rate: "too many abandoned: write a better brief or use a stronger setup"
    Groups with neither problem are left out."""
        # TODO: write this (see the docstring and the lab page).
    raise NotImplementedError("advice")
