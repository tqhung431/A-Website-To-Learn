"""Attention by hand: which earlier word does "nó" look at? Then a random block and causality."""
import numpy as np

from attention import attention, block, causal_mask, random_block_params

words = ["khách", "gọi", "trà_đào", "rồi", "nói", "nó", "rất", "thơm"]
# Hand-made 4-number vectors: [is a drink, is a person, is a pronoun, anything else]
E = {
    "khách": [0, 1, 0, 0], "trà_đào": [1, 0, 0, 0], "nó": [0, 0, 1, 0],
}
X = np.array([E.get(w, [0, 0, 0, 1]) for w in words], dtype=float)
# The query of a pronoun asks "where is a drink?"; keys say what each word is; values copy it.
Wq = np.zeros((4, 4))
Wq[2, 0] = 4.0  # pronoun -> looks for the drink direction
Wq[3, 3] = 1.0
Wk = np.eye(4) * 2
out, w = attention(X @ Wq, X @ Wk, X, causal_mask(len(words)))
i = words.index("nó")
print("attention weights of 'nó' over the words it can see (causal: only the past):")
for j in range(i + 1):
    print(f"  {words[j]:<8} {w[i, j]:5.1%}  {'#' * int(w[i, j] * 40)}")
print(f"new vector of 'nó': {np.round(out[i], 2)}  (it now carries 'drink')")

rng = np.random.default_rng(0)
p = random_block_params(16, 64, rng)
Xr = rng.normal(size=(8, 16))
a = block(Xr, p, 4)
Xr2 = Xr.copy()
Xr2[-1] = rng.normal(size=16)
b = block(Xr2, p, 4)
print("\none random block, 8 tokens, d = 16, 4 heads; change only the last token:")
print("  largest change in tokens 0-6:", f"{np.abs(a[:-1] - b[:-1]).max():.1e}")
print("  change in token 7:          ", f"{np.abs(a[-1] - b[-1]).max():.2f}")
