"""Given: request streams for cache experiments."""
import bisect
import itertools
import random


def zipf_keys(n_keys, s, count, seed):
    """count keys drawn from n_keys with Zipf exponent s: key i has weight 1/(i+1)**s.

    Real traffic looks like this: a few keys are very popular, most are rarely asked for.
    """
    rng = random.Random(seed)
    cum = list(itertools.accumulate(1 / (i + 1) ** s for i in range(n_keys)))
    return [f"k{bisect.bisect_left(cum, rng.random() * cum[-1])}" for _ in range(count)]
