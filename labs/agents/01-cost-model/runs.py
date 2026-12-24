"""Recorded attempts at one task, "fix the flaky checkout test", 10 attempts per model setup. (Given.)

The numbers are made up for the lab, but shaped like real logs: a weaker setup uses fewer tokens per
request, needs more requests per attempt and finishes less often. Each attempt is the list of requests
the agent made; the first request writes the prompt cache, later ones read it.
"""


def _attempt(turns, prompt, grow, out, cached=True):
    reqs = []
    for t in range(turns):
        size = prompt + grow * t
        if cached and t:
            reqs.append({"input_tokens": grow, "cache_read": size - grow, "output_tokens": out})
        elif cached:
            reqs.append({"input_tokens": 0, "cache_write": size, "output_tokens": out})
        else:
            reqs.append({"input_tokens": size, "output_tokens": out})
    return reqs


# (model, effort): (turns per attempt, base prompt, tokens added per turn, output per turn, successes of 10)
SETUPS = {
    ("claude-haiku-5-5", "medium"):  (30, 18_000, 3_000, 900, 2),
    ("claude-sonnet-5-6", "medium"): (16, 18_000, 3_500, 1_400, 7),
    ("claude-opus-5-6", "low"):      (9, 18_000, 4_000, 1_100, 8),
    ("claude-opus-5-6", "high"):     (12, 18_000, 4_500, 2_600, 9),
    ("claude-fable-5-2", "high"):    (8, 18_000, 4_500, 2_400, 10),
}


def attempts(setup, cached=True):
    turns, prompt, grow, out, wins = SETUPS[setup]
    return [(_attempt(turns, prompt, grow, out, cached), i < wins) for i in range(10)]
