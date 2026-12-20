"""Lab 6.2: scaled dot-product attention, multi-head attention and one transformer block (forward only).

Shapes: a sequence is X of shape (T, d): T tokens, d numbers each. Attention lets every token
build its new vector as a weighted average of the value vectors of the tokens it may see, with
weights from how well its query matches their keys.
"""
import numpy as np


def softmax(Z, axis=-1):
    """Given: a stable softmax (Lab 0.2)."""
    E = np.exp(Z - Z.max(axis=axis, keepdims=True))
    return E / E.sum(axis=axis, keepdims=True)


def causal_mask(T):
    """(T, T) boolean matrix, True where token i may look at token j: j <= i (itself and the past)."""
    return np.tril(np.ones((T, T), dtype=bool))


def attention(Q, K, V, mask=None):
    """softmax(Q K^T / sqrt(d_k)) V for Q, K (..., T, d_k) and V (..., T, d_v).

    Where mask is False the score is set to -inf before the softmax (weight exactly 0).
    Returns (output (..., T, d_v), weights (..., T, T)); every row of weights sums to 1.
    """
    d_k = Q.shape[-1]
    scores = Q @ np.swapaxes(K, -1, -2) / np.sqrt(d_k)
    if mask is not None:
        scores = np.where(mask, scores, -np.inf)
    w = softmax(scores)
    return w @ V, w


def split_heads(X, h):
    """(T, d) -> (h, T, d // h): head i gets columns i*(d//h) .. (i+1)*(d//h) - 1."""
    T, d = X.shape
    return X.reshape(T, h, d // h).transpose(1, 0, 2)


def merge_heads(H):
    """(h, T, dh) -> (T, h * dh): the inverse of split_heads."""
    h, T, dh = H.shape
    return H.transpose(1, 0, 2).reshape(T, h * dh)


def multi_head_attention(X, Wq, Wk, Wv, Wo, h, causal=True):
    """Project X to queries, keys and values (each (d, d)), attend in h heads, merge, project with Wo.

    Returns (output (T, d), weights (h, T, T)).
    """
    T = X.shape[0]
    Q, K, V = (split_heads(X @ W, h) for W in (Wq, Wk, Wv))
    out, w = attention(Q, K, V, causal_mask(T) if causal else None)
    return merge_heads(out) @ Wo, w


def positional_encoding(T, d):
    """Sinusoidal positions (T, d), d even: PE[p, 2i] = sin(p / 10000^(2i/d)), PE[p, 2i+1] = cos(same).

    Attention by itself ignores order (shuffle the tokens and each one gets the same weights over
    the same set); adding PE to X gives every position its own pattern.
    """
    p = np.arange(T)[:, None]
    i = np.arange(d // 2)[None, :]
    angle = p / 10000 ** (2 * i / d)
    PE = np.zeros((T, d))
    PE[:, 0::2] = np.sin(angle)
    PE[:, 1::2] = np.cos(angle)
    return PE


def layer_norm(X, gain, bias, eps=1e-5):
    """Each row to mean 0 and variance 1 (variance with ddof 0, eps inside the sqrt), then * gain + bias."""
    mu = X.mean(axis=-1, keepdims=True)
    var = X.var(axis=-1, keepdims=True)
    return (X - mu) / np.sqrt(var + eps) * gain + bias


def block(X, p, h):
    """One pre-norm transformer block:
        X = X + MHA(layer_norm(X))          (attention: tokens exchange information)
        X = X + MLP(layer_norm(X))          (MLP: each token thinks on its own)
    with MLP(Z) = relu(Z @ W1 + b1) @ W2 + b2. p is a dict with keys
    ln1_g, ln1_b, Wq, Wk, Wv, Wo, ln2_g, ln2_b, W1, b1, W2, b2.
    """
    a, _ = multi_head_attention(layer_norm(X, p["ln1_g"], p["ln1_b"]), p["Wq"], p["Wk"], p["Wv"], p["Wo"], h)
    X = X + a
    Z = layer_norm(X, p["ln2_g"], p["ln2_b"])
    return X + np.maximum(Z @ p["W1"] + p["b1"], 0) @ p["W2"] + p["b2"]


def random_block_params(d, d_ff, rng):
    """Given: random weights for block()."""
    s = 1 / np.sqrt(d)
    return {
        "ln1_g": np.ones(d), "ln1_b": np.zeros(d), "ln2_g": np.ones(d), "ln2_b": np.zeros(d),
        "Wq": rng.normal(0, s, (d, d)), "Wk": rng.normal(0, s, (d, d)),
        "Wv": rng.normal(0, s, (d, d)), "Wo": rng.normal(0, s, (d, d)),
        "W1": rng.normal(0, s, (d, d_ff)), "b1": np.zeros(d_ff),
        "W2": rng.normal(0, 1 / np.sqrt(d_ff), (d_ff, d)), "b2": np.zeros(d),
    }
