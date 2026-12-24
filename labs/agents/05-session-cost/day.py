"""One working day with an agent: three unrelated tasks and a lunch break. (Given; made-up numbers.)"""


def workday():
    turns, t = [], 0
    plan = [("bugfix", 16, 2_500, 700), ("lunch", 0, 0, 0), ("feature", 24, 3_000, 900), ("docs", 10, 1_500, 500)]
    for task, n, new, out in plan:
        if task == "lunch":
            t += 45 * 60                     # 45 minutes away: every 5-minute cache entry has expired
            continue
        for _ in range(n):
            turns.append({"t": t, "task": task, "new": new, "out": out})
            t += 90                          # a turn every 90 s: you read, think, answer
    return turns
