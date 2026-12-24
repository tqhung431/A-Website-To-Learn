"""Claude API list prices, $ per 1M tokens, as published in December 2026. (Given.)

Prices change: check https://platform.claude.com/docs/en/about-claude/pricing before you rely on them.
cache_read is what a cached input token costs; writing the cache costs 1.25x input (5-minute TTL) or
2x input (1-hour TTL); the Batch API halves the price of a request. Claude Haiku 5.5 has a higher
tier for prompts above 100K tokens ("long").
"""

PRICES = {
    "claude-fable-5-2":  {"input": 8.00, "output": 40.00, "cache_read": 0.20},
    "claude-opus-5-6":   {"input": 4.00, "output": 20.00, "cache_read": 0.20},
    "claude-sonnet-5-6": {"input": 2.00, "output": 10.00, "cache_read": 0.10},
    "claude-haiku-5-5":  {"input": 0.10, "output": 0.50, "cache_read": 0.01,
                          "long": {"above": 100_000, "input": 0.50, "output": 2.50, "cache_read": 0.05}},
}

CACHE_WRITE = {"5m": 1.25, "1h": 2.0}   # multiplier on the input price
BATCH_DISCOUNT = 0.5
