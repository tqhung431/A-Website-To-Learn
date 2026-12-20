"""Lab 7.1: decoding, the part of an LLM you control at inference time.

The model gives logits; the decoder turns them into the next token. Greedy always takes the top
one; sampling draws from the softmax, reshaped by temperature and cut by top-k or top-p.
"""
import numpy as np


def probs_with_temperature(logits, temperature):
    """softmax(logits / temperature). temperature == 0 means greedy: probability 1 on the argmax
    (the first one on a tie)."""
    # TODO: handle 0 first (np.zeros, then 1.0 at np.argmax); otherwise a stable softmax of
    # logits / temperature.
    raise NotImplementedError("probs_with_temperature")


def top_k(probs, k):
    """Keep the k most likely entries (ties: lower index first), zero the rest, renormalise."""
    # TODO: keep = np.argsort(-probs, kind="stable")[:k].
    raise NotImplementedError("top_k")


def top_p(probs, p):
    """Nucleus: keep the smallest set of most likely entries whose total probability is >= p.

    Sort by decreasing probability (stable), keep entries up to and including the first one at
    which the running sum reaches p, zero the rest, renormalise.
    """
    # TODO: order = np.argsort(-probs, kind="stable"); csum = np.cumsum(probs[order]);
    # n = np.searchsorted(csum, p - 1e-12) + 1 entries are kept.
    raise NotImplementedError("top_p")


def entropy(probs):
    """Entropy in bits: -sum p log2 p over the entries with p > 0. 0 = certain."""
    raise NotImplementedError("entropy")


def next_token(logits, rng, temperature=1.0, k=None, p=None):
    """Index of the next token: temperature first, then top-k, then top-p, then one draw with rng."""
    # TODO: probs = probs_with_temperature(...); apply top_k / top_p when given;
    # return int(rng.choice(len(probs), p=probs)).
    raise NotImplementedError("next_token")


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
