"""Measured results per task category and model setup. (Given; made-up numbers shaped like real evals.)

For each category: how many minutes a person spends reviewing one attempt, and for each setup
(model, effort): the share of attempts that were accepted, and the tokens one attempt used.
Run your own 10-20 tasks per category before you trust numbers like these.
"""

TABLE = {
    "find usages": {"review": 1, "runs": {
        ("claude-haiku-5-5", "low"):     (0.95, 60_000, 1_500),
        ("claude-sonnet-5-6", "low"):    (0.97, 50_000, 1_500),
        ("claude-opus-5-6", "medium"):   (0.98, 45_000, 2_000),
    }},
    "rename across files": {"review": 5, "runs": {
        ("claude-haiku-5-5", "medium"):  (0.60, 120_000, 8_000),
        ("claude-sonnet-5-6", "medium"): (0.95, 90_000, 7_000),
        ("claude-opus-5-6", "medium"):   (0.97, 80_000, 7_000),
    }},
    "bug in unfamiliar code": {"review": 15, "runs": {
        ("claude-haiku-5-5", "high"):    (0.10, 400_000, 20_000),
        ("claude-sonnet-5-6", "high"):   (0.50, 350_000, 25_000),
        ("claude-opus-5-6", "low"):      (0.70, 200_000, 12_000),
        ("claude-opus-5-6", "high"):     (0.85, 300_000, 30_000),
        ("claude-fable-5-2", "high"):    (0.95, 250_000, 25_000),
    }},
    "feature from a spec": {"review": 20, "runs": {
        ("claude-sonnet-5-6", "medium"): (0.80, 500_000, 40_000),
        ("claude-opus-5-6", "medium"):   (0.90, 450_000, 35_000),
        ("claude-fable-5-2", "high"):    (0.92, 400_000, 35_000),
    }},
    "design a migration plan": {"review": 30, "runs": {
        ("claude-opus-5-6", "high"):     (0.60, 150_000, 15_000),
        ("claude-fable-5-2", "high"):    (0.85, 150_000, 15_000),
    }},
}
