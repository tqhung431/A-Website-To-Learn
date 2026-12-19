"""Given: a 5-second outage and four retry policies. Who comes back?"""
import random

from retry import RetryBudget, RetryPolicy
from storm import amplification, simulate, success_rate

policies = {
    "no retries": lambda c: RetryPolicy(1, 0.1, 2, random.Random(1)),
    "3 retries, 10 ms apart": lambda c: RetryPolicy(4, 0.01, 0.01, random.Random(1), "none"),
    "3 retries, backoff+jitter": lambda c: RetryPolicy(4, 0.1, 2, random.Random(1), "full"),
    "same + 10 % retry budget": lambda c: RetryPolicy(4, 0.1, 2, random.Random(1), "full",
                                                      RetryBudget(0.1, 1, 10, clock=c)),
}
print("1000 req/s; the server serves 1200/s but is down from t = 10 s to 15 s")
print(f"{'':28}{'success rate in each 5 s window':^48}{'load x':>8}")
print(f"{'':28}" + "".join(f"{s:>4}s" for s in range(0, 60, 5)) + f"{'(30-60s)':>10}")
for name, make in policies.items():
    r = simulate(make)
    rates = "".join(f"{success_rate(r, s, s + 5):>5.0%}" for s in range(0, 60, 5))
    print(f"{name:28}{rates}{amplification(r, 30, 60):>8.1f}")
