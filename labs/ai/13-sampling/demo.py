"""The same prompt decoded five ways."""
import numpy as np

from sampling import entropy, generate, probs_with_temperature, top_p
from toy_model import INDEX, VOCAB, next_logits

prompt = ["<s>", "bạn", "có", "thể"]
L = next_logits(prompt)
print("next word after 'bạn có thể':")
for t in (0.5, 1.0, 2.0):
    p = probs_with_temperature(L, t)
    top = np.argsort(-p)[:3]
    print(f"  T={t}: " + ", ".join(f"{VOCAB[i]} {p[i]:.0%}" for i in top) +
          f"   entropy {entropy(p):.2f} bits, {int((top_p(p, 0.9) > 0).sum())} words in top-p 0.9")
settings = [("greedy", dict(temperature=0)), ("T 0.7", dict(temperature=0.7)),
            ("T 1.0", dict(temperature=1.0)), ("T 1.0 top-p 0.9", dict(temperature=1.0, p=0.9)),
            ("T 2.0", dict(temperature=2.0))]
for name, kw in settings:
    print(f"\n{name}:")
    for seed in range(3):
        words = generate(next_logits, VOCAB, prompt, np.random.default_rng(seed), max_tokens=14, **kw)
        print("  bạn có thể " + " ".join(words))
