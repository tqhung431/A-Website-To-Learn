"""Pick a model and effort per task category, and price a fan-out to parallel workers."""
import math

from pricing import request_cost


def expected_cost(model, p, in_tokens, out_tokens, *, review_minutes, hourly_rate):
    """Expected dollars per accepted result: (tokens of one attempt + review_minutes of a person at
    hourly_rate) / p, because on average 1/p attempts are needed. math.inf when p is 0."""
        # TODO: write this (see the docstring and the lab page).
    raise NotImplementedError("expected_cost")


def route(table, category, *, min_success=0.7, hourly_rate=60.0):
    """Return ((model, effort), expected cost) for the setup with the lowest expected_cost among those
    whose success rate is at least min_success, using the category's "review" minutes.
    (None, math.inf) when no setup reaches min_success. Ties go to the setup listed first."""
        # TODO: write this (see the docstring and the lab page).
    raise NotImplementedError("route")


def single_agent_cost(model, n, *, base, per_item, out_per_item):
    """One agent works through n items in one conversation. Request i (from 0) has the prompt
    base + i * (per_item + out_per_item) + per_item. The cache is warm: request i reads the previous
    request's prompt (for i = 0: base, cached earlier) and writes the rest. Returns dollars."""
        # TODO: write this (see the docstring and the lab page).
    raise NotImplementedError("single_agent_cost")


def fanout_cost(lead, worker, n, *, lead_base, worker_base, per_item, out_per_item, lead_out):
    """A lead agent sends each of n items to a fresh worker, then reads the n results.

    - each worker makes one request: prompt worker_base + per_item, output out_per_item; the first
      worker writes worker_base to the cache, the others read it; per_item is always written
    - the lead makes one request after the workers: prompt lead_base + n * out_per_item, uncached,
      output lead_out
    Returns dollars for lead and workers together."""
        # TODO: write this (see the docstring and the lab page).
    raise NotImplementedError("fanout_cost")


def wall_minutes(n, *, minutes_per_item, parallel=1, lead_minutes=0.0):
    """Elapsed minutes: lead_minutes + ceil(n / parallel) rounds of minutes_per_item."""
        # TODO: write this (see the docstring and the lab page).
    raise NotImplementedError("wall_minutes")
