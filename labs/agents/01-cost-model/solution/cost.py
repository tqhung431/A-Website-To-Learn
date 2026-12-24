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
    # Reference solution.
    p = PRICES[model]
    prompt = input_tokens + cache_read + cache_write
    if "long" in p and prompt > p["long"]["above"]:
        p = p["long"]
    dollars = (input_tokens * p["input"] + output_tokens * p["output"] + cache_read * p["cache_read"]
               + cache_write * p["input"] * CACHE_WRITE[ttl]) / 1_000_000
    return dollars * BATCH_DISCOUNT if batch else dollars


def attempt_cost(model, requests):
    """Dollars for one attempt at a task: a list of requests, each a dict of request_cost's keyword
    arguments (input_tokens, output_tokens, and optionally cache_read, cache_write, ttl, batch)."""
    # Reference solution.
    return sum(request_cost(model, **r) for r in requests)


def cost_per_success(attempts, *, review_minutes=0.0, hourly_rate=0.0):
    """Dollars per finished task over a list of attempts, each (token_dollars, succeeded).

    Every attempt costs its tokens plus review_minutes of a person's time at hourly_rate: someone
    reads each result, the failed ones too. Divide the total by the number of successes;
    math.inf when nothing succeeded.
    """
    # Reference solution.
    wins = sum(1 for _, ok in attempts if ok)
    total = sum(d for d, _ in attempts) + len(attempts) * review_minutes / 60 * hourly_rate
    return total / wins if wins else math.inf


def cheapest(options):
    """options: {name: cost per success}. Return (name, cost) with the lowest finite cost,
    or (None, math.inf) when none is finite. Ties go to the first name in the dict."""
    # Reference solution.
    best = (None, math.inf)
    for name, c in options.items():
        if c < best[1]:
            best = (name, c)
    return best
