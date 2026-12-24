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
    # Reference solution.
    window = TTL_SECONDS[ttl]
    hist, prev_t, prev_prompt, shared = 0, None, 0, 0
    out = {"cost": 0.0, "by_task": {}, "requests": 0, "compactions": 0}
    read_total = prompt_total = 0
    prev_task = None

    def send(t, task, prompt, out_tokens, shared_prefix):
        nonlocal prev_t, prev_prompt, read_total, prompt_total
        warm = prev_t is not None and t - prev_t <= window
        read = min(shared_prefix, prompt) if warm else 0
        c = request_cost(model, 0, out_tokens, cache_read=read, cache_write=prompt - read, ttl=ttl)
        out["cost"] += c
        out["by_task"][task] = out["by_task"].get(task, 0.0) + c
        out["requests"] += 1
        read_total += read
        prompt_total += prompt
        prev_t, prev_prompt = t, prompt

    for turn in turns:
        t, task = turn["t"], turn["task"]
        shared = prev_prompt
        if clear_between_tasks and prev_task is not None and task != prev_task:
            hist, shared = 0, base
        if compact_at is not None and base + hist > compact_at:
            send(t, task, base + hist, summary_tokens, shared)
            out["compactions"] += 1
            hist, shared = summary_tokens, base
        prompt = base + hist + turn["new"]
        send(t, task, prompt, turn["out"], shared)
        hist += turn["new"] + turn["out"]
        prev_task = task
    out["hit_rate"] = read_total / prompt_total if prompt_total else 0.0
    return out
