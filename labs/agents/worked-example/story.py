"""The story of one feature: attempts, and the sessions they ran in.

The diffs are real and are tested on every replay. They were written for this lesson to show typical turns;
they are not a recording of a model. Tokens and minutes are assumptions, shaped like a small repo.
"""

ATTEMPTS = [   # (folder in steps/, what the agent says, the decision when the tests and the guard have spoken)
    ("1", "add to_csv() with a test"),
    ("2a", "add GET /orders/export.csv"),
    ("2b", "correction 1: catch the IndexError in the endpoint"),
    ("2c", "correction 2: all tests pass now"),
    ("2d", "after /clear: fix the header in to_csv()"),
    ("3", "add the link on the orders page"),
    ("4", "after the review: customer names cannot be formulas"),
    ("5", "after opening the file in Excel: mark it as UTF-8"),
]
ALLOWED = ("orders/*", "tests/*")

OPUS, SONNET, FABLE = "claude-opus-5-6", "claude-sonnet-5-6", "claude-fable-5-2"

SESSIONS = [   # name, model, effort, turns, new input tokens per turn, output tokens per turn, your minutes
    ("plan + interview", OPUS, "high", 14, 3_000, 900, 12),
    ("step 1: writer", SONNET, "medium", 8, 1_800, 700, 3),
    ("step 2: endpoint", SONNET, "medium", 14, 2_000, 700, 6),
    ("step 2 again", SONNET, "medium", 7, 1_800, 700, 4),
    ("step 3: link", SONNET, "medium", 5, 1_500, 500, 2),
    ("review", OPUS, "medium", 6, 2_500, 600, 4),
    ("step 4: formulas", SONNET, "medium", 6, 1_800, 600, 3),
    ("step 5: Excel", SONNET, "medium", 4, 1_500, 500, 5),
    ("read and merge", None, "", 0, 0, 0, 4),
]
SECONDS_PER_TURN = 40
HOURLY_RATE = 60
