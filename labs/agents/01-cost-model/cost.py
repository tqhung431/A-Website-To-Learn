"""What one request costs, and what one *finished task* costs."""
import math

from prices import BATCH_DISCOUNT, CACHE_WRITE, PRICES


def request_cost(model, input_tokens, output_tokens, *, cache_read=0, cache_write=0, ttl="5m", batch=False):
    """Dollars for one request.

    input_tokens are the uncached input tokens; cache_read and cache_write are counted separately
    (the API reports the three apart). The prompt size is input_tokens + cache_read + cache_write.
    - Use the model's "long" tier prices when the model has one and the prompt is above its "above".
    - cache_write tokens cost CACHE_WRITE[ttl] x the input price; cache_read tokens cost cache_read.
    - batch=True multiplies the whole request by BATCH_DISCOUNT.
    """
        # TODO: write this (see the docstring and the lab page).
    raise NotImplementedError("request_cost")


def attempt_cost(model, requests):
    """Dollars for one attempt at a task: a list of requests, each a dict of request_cost's keyword
    arguments (input_tokens, output_tokens, and optionally cache_read, cache_write, ttl, batch)."""
        # TODO: write this (see the docstring and the lab page).
    raise NotImplementedError("attempt_cost")


def cost_per_success(attempts, *, review_minutes=0.0, hourly_rate=0.0):
    """Dollars per finished task over a list of attempts, each (token_dollars, succeeded).

    Every attempt costs its tokens plus review_minutes of a person's time at hourly_rate: someone
    reads each result, the failed ones too. Divide the total by the number of successes;
    math.inf when nothing succeeded.
    """
        # TODO: write this (see the docstring and the lab page).
    raise NotImplementedError("cost_per_success")


def cheapest(options):
    """options: {name: cost per success}. Return (name, cost) with the lowest finite cost,
    or (None, math.inf) when none is finite. Ties go to the first name in the dict."""
        # TODO: write this (see the docstring and the lab page).
    raise NotImplementedError("cheapest")
