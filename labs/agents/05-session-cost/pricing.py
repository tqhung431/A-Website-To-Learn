"""request_cost from Lab 1.1, given here so this lab stands alone."""
from prices import BATCH_DISCOUNT, CACHE_WRITE, PRICES


def request_cost(model, input_tokens, output_tokens, *, cache_read=0, cache_write=0, ttl="5m", batch=False):
    p = PRICES[model]
    if "long" in p and input_tokens + cache_read + cache_write > p["long"]["above"]:
        p = p["long"]
    dollars = (input_tokens * p["input"] + output_tokens * p["output"] + cache_read * p["cache_read"]
               + cache_write * p["input"] * CACHE_WRITE[ttl]) / 1_000_000
    return dollars * BATCH_DISCOUNT if batch else dollars
