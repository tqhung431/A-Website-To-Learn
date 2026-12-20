"""Lab 7.1: decoding, the part of an LLM you control at inference time.

The model gives logits; the decoder turns them into the next token. Greedy always takes the top
one; sampling draws from the softmax, reshaped by temperature and cut by top-k or top-p.
"""
import numpy as np


def probs_with_temperature(logits, temperature):
    """softmax(logits / temperature). temperature == 0 means greedy: probability 1 on the argmax
    (the first one on a tie)."""
    logits = np.asarray(logits, dtype=float)
    if temperature == 0:
        p = np.zeros_like(logits)
        p[np.argmax(logits)] = 1.0
        return p
    z = logits / temperature
    e = np.exp(z - z.max())
    return e / e.sum()


def top_k(probs, k):
    """Keep the k most likely entries (ties: lower index first), zero the rest, renormalise."""
    keep = np.argsort(-probs, kind="stable")[:k]
    out = np.zeros_like(probs)
    out[keep] = probs[keep]
    return out / out.sum()


def top_p(probs, p):
    """Nucleus: keep the smallest set of most likely entries whose total probability is >= p.

    Sort by decreasing probability (stable), keep entries up to and including the first one at
    which the running sum reaches p, zero the rest, renormalise.
    """
    order = np.argsort(-probs, kind="stable")
    csum = np.cumsum(probs[order])
    n = int(np.searchsorted(csum, p - 1e-12)) + 1
    keep = order[:n]
    out = np.zeros_like(probs)
    out[keep] = probs[keep]
    return out / out.sum()


def entropy(probs):
    """Entropy in bits: -sum p log2 p over the entries with p > 0. 0 = certain."""
    q = probs[probs > 0]
    return float(-(q * np.log2(q)).sum())


def next_token(logits, rng, temperature=1.0, k=None, p=None):
    """Index of the next token: temperature first, then top-k, then top-p, then one draw with rng."""
    probs = probs_with_temperature(logits, temperature)
    if k is not None:
        probs = top_k(probs, k)
    if p is not None:
        probs = top_p(probs, p)
    return int(rng.choice(len(probs), p=probs))


def generate(next_logits, vocab, prompt, rng, max_tokens=20, **decode):
    """Given: extend the list of words `prompt` until "</s>" or max_tokens; returns the new words."""
    tokens = list(prompt)
    out = []
    for _ in range(max_tokens):
        w = vocab[next_token(next_logits(tokens), rng, **decode)]
        if w == "</s>":
            break
        tokens.append(w)
        out.append(w)
    return out
