"""What a coding session costs turn by turn: the whole conversation is re-sent on every request."""
from pricing import request_cost

TTL_SECONDS = {"5m": 300, "1h": 3600}


def simulate(turns, model, *, base=20_000, ttl="5m", clear_between_tasks=False,
             compact_at=None, summary_tokens=3_000):
    """Replay a session and return {"cost", "by_task", "requests", "compactions", "hit_rate"}.

    turns: list of {"t": start second, "task": name, "new": new input tokens, "out": output tokens}.
    The prompt of a request is base (system prompt, tools, CLAUDE.md) + history + new. Caching works
    on the prompt prefix; every request writes what it did not read:
      - warm: this request starts at most TTL_SECONDS[ttl] after the previous request started
      - cache_read = the prefix this prompt shares with the previous prompt, if warm, else 0:
        the whole previous prompt if the history was kept, only `base` after a clear
      - cache_write = prompt - cache_read; cost = request_cost(model, 0, out, cache_read=...,
        cache_write=..., ttl=ttl)
      - after the request: history += new + out
    Before a turn:
      - clear_between_tasks and the task differs from the previous turn's: history = 0 (/clear)
      - compact_at is set and base + history > compact_at: one extra compaction request at the
        same t, prompt base + history (cached as above), out summary_tokens; it costs like any
        request and counts in "requests", in "compactions" and in the turn's task; then
        history = summary_tokens and the next request shares only `base` with it
    by_task: {task: dollars} in first-seen order. hit_rate: cache_read tokens / prompt tokens, all requests.
    """
        # TODO: write this (see the docstring and the lab page).
    raise NotImplementedError("simulate")
