"""Train a bigram model on drink names and generate new ones."""
import numpy as np

from bigram import build_vocab, count_bigrams, nll, sample, to_probs
from names import split

train, test = split()
itos, stoi = build_vocab(train + test)
N = count_bigrams(train, stoi)
V = len(itos)
print(f"{len(train)} names to train, {len(test)} to test, {V} symbols (characters + '.')")
print(f"  uniform model:  nll {np.log(V):.2f}  perplexity {V}")
for alpha in (0.01, 0.5, 5.0):
    P = to_probs(N, alpha)
    print(f"  bigram a={alpha:<4}: nll train {nll(train, P, stoi):.2f}, test {nll(test, P, stoi):.2f}, "
          f"perplexity {np.exp(nll(test, P, stoi)):.1f}")
P = to_probs(N, 0.01)
row = P[stoi["t"]]
top = np.argsort(-row)[:4]
print("  after 't':", ", ".join(f"{itos[i]!r} {row[i]:.0%}" for i in top))
rng = np.random.default_rng(0)
for t in (0.3, 1.0, 1.5):
    print(f"\ntemperature {t}:")
    print("  " + " | ".join(sample(P, itos, rng, t) for _ in range(6)))
