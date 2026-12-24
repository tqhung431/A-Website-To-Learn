"""Two weeks of one developer's agent tasks, logged as they happened. (Given; made-up numbers.)

Per task: the category; the model setup; dollars of tokens; the developer's own minutes on it
(writing the brief, steering, reviewing, fixing up); the estimate, written down BEFORE starting, of
how long the task would take by hand; whether the change was merged; and whether it felt faster.
"""

_ROWS = """
id  category        setup            dollars  human  estimate  merged  felt
t01 tests           sonnet-5-6 med      0.42     12        45  yes     yes
t02 tests           sonnet-5-6 med      0.38     10        40  yes     yes
t03 tests           sonnet-5-6 med      0.55     25        30  yes     yes
t04 tests           haiku-5-5 med       0.04     35        30  no      yes
t05 tests           sonnet-5-6 med      0.47     15        50  yes     yes
t06 boilerplate     haiku-5-5 low       0.02      6        25  yes     yes
t07 boilerplate     haiku-5-5 low       0.03      8        30  yes     yes
t08 boilerplate     sonnet-5-6 low      0.12      5        20  yes     yes
t09 boilerplate     haiku-5-5 low       0.02     20        15  yes     no
t10 legacy-bug      opus-5-6 high       2.80     95        60  yes     yes
t11 legacy-bug      opus-5-6 high       3.40    120        90  yes     yes
t12 legacy-bug      sonnet-5-6 high     1.90     80        45  no      yes
t13 legacy-bug      opus-5-6 high       2.10     40        60  yes     yes
t14 legacy-bug      fable-5-2 high      4.60     70        90  yes     yes
t15 own-refactor    opus-5-6 med        1.10     30        90  yes     yes
t16 own-refactor    opus-5-6 med        0.90     25        60  yes     yes
t17 own-refactor    sonnet-5-6 med      0.60     45        40  yes     no
t18 own-refactor    opus-5-6 med        1.30     35       120  yes     yes
t19 ui-tweak        sonnet-5-6 low      0.20     15        20  yes     yes
t20 ui-tweak        sonnet-5-6 low      0.25     30        20  yes     no
t21 ui-tweak        haiku-5-5 low       0.03     25        15  no      no
t22 ui-tweak        sonnet-5-6 low      0.18     10        15  yes     yes
"""


def records():
    lines = [l.split() for l in _ROWS.strip().splitlines()]
    out = []
    for row in lines[1:]:
        tid, cat, model, effort, dollars, human, est, merged, felt = row
        out.append({"id": tid, "category": cat, "setup": f"{model} {effort}", "dollars": float(dollars),
                    "human": int(human), "estimate": int(est), "merged": merged == "yes", "felt_faster": felt == "yes"})
    return out
