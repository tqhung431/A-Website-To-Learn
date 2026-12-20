"""Lab 4.2: a multi-layer perceptron in numpy, forward and backward by hand, for a whole batch.

Lab 4.1 did the chain rule one number at a time; here every layer is a matrix product, and the
backward pass of each layer is a few matrix products too. sizes = [2, 64, 3] means 2 inputs, one
hidden layer of 64 ReLU units, 3 outputs (logits, one per class).
"""
import numpy as np


def init_params(sizes, rng):
    """He initialisation: W[i] ~ normal(0, sqrt(2 / fan_in)) of shape (sizes[i], sizes[i+1]), b[i] = 0.

    Returns a list of (W, b) pairs.
    """
    return [(rng.normal(0, np.sqrt(2 / a), size=(a, b)), np.zeros(b)) for a, b in zip(sizes, sizes[1:])]


def forward(params, X):
    """Logits for X (n, d), plus a cache for backward.

    Every layer computes Z = A @ W + b; hidden layers then apply ReLU (A = max(Z, 0)); the last
    layer does not. The cache must hold what backward needs: the input A of every layer and its Z.
    """
    A = X
    cache = []
    for i, (W, b) in enumerate(params):
        Z = A @ W + b
        cache.append((A, Z))
        A = np.maximum(Z, 0) if i < len(params) - 1 else Z
    return A, cache


def softmax_cross_entropy(logits, y):
    """Mean cross-entropy of the softmax of logits against integer labels y, and its gradient.

    Returns (loss, dlogits) where dlogits = (softmax(logits) - one_hot(y)) / n: the gradient of
    softmax followed by cross-entropy is that simple.
    """
    n = len(y)
    Z = logits - logits.max(axis=1, keepdims=True)
    P = np.exp(Z)
    P /= P.sum(axis=1, keepdims=True)
    loss = float(-np.mean(np.log(P[np.arange(n), y])))
    d = P.copy()
    d[np.arange(n), y] -= 1
    return loss, d / n


def backward(params, cache, dlogits):
    """Gradients [(dW, db), ...] in the same order as params.

    Going from the last layer to the first, with dZ the gradient at a layer's output Z:
        dW = A.T @ dZ        db = dZ.sum(axis=0)        dA = dZ @ W.T
    and before a ReLU layer's dZ: dZ = dA * (Z > 0).
    """
    grads = [None] * len(params)
    dZ = dlogits
    for i in range(len(params) - 1, -1, -1):
        A, _ = cache[i]
        W, _ = params[i]
        grads[i] = (A.T @ dZ, dZ.sum(axis=0))
        if i > 0:
            dA = dZ @ W.T
            dZ = dA * (cache[i - 1][1] > 0)
    return grads


def train(X, y, sizes, lr=1.0, epochs=500, batch_size=None, seed=0):
    """Gradient descent (mini-batch when batch_size is set). Returns (params, losses per epoch)."""
    rng = np.random.default_rng(seed)
    params = init_params(sizes, rng)
    n = len(X)
    bs = batch_size or n
    losses = []
    for _ in range(epochs):
        idx = rng.permutation(n) if batch_size else np.arange(n)
        for s in range(0, n, bs):
            b = idx[s : s + bs]
            logits, cache = forward(params, X[b])
            _, d = softmax_cross_entropy(logits, y[b])
            grads = backward(params, cache, d)
            params = [(W - lr * dW, bb - lr * db) for (W, bb), (dW, db) in zip(params, grads)]
        losses.append(softmax_cross_entropy(forward(params, X)[0], y)[0])
    return params, losses


def accuracy(params, X, y):
    """Given."""
    return float((forward(params, X)[0].argmax(axis=1) == y).mean())
