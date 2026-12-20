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
    raise NotImplementedError("init_params")


def forward(params, X):
    """Logits for X (n, d), plus a cache for backward.

    Every layer computes Z = A @ W + b; hidden layers then apply ReLU (A = max(Z, 0)); the last
    layer does not. The cache must hold what backward needs: the input A of every layer and its Z.
    """
    # TODO: A = X; for each layer append (A, Z) to the cache; apply np.maximum(Z, 0) except after
    # the last layer. Return (Z of the last layer, cache).
    raise NotImplementedError("forward")


def softmax_cross_entropy(logits, y):
    """Mean cross-entropy of the softmax of logits against integer labels y, and its gradient.

    Returns (loss, dlogits) where dlogits = (softmax(logits) - one_hot(y)) / n: the gradient of
    softmax followed by cross-entropy is that simple.
    """
    # TODO: subtract the row max, P = exp / sum, loss = -mean(log P[range(n), y]), then
    # dlogits = P.copy(); dlogits[range(n), y] -= 1; dlogits /= n.
    raise NotImplementedError("softmax_cross_entropy")


def backward(params, cache, dlogits):
    """Gradients [(dW, db), ...] in the same order as params.

    Going from the last layer to the first, with dZ the gradient at a layer's output Z:
        dW = A.T @ dZ        db = dZ.sum(axis=0)        dA = dZ @ W.T
    and before a ReLU layer's dZ: dZ = dA * (Z > 0).
    """
    # TODO: start with dZ = dlogits at the last layer and walk the layers in reverse.
    raise NotImplementedError("backward")


def train(X, y, sizes, lr=1.0, epochs=500, batch_size=None, seed=0):
    """Gradient descent (mini-batch when batch_size is set). Returns (params, losses per epoch)."""
    # TODO: init_params with np.random.default_rng(seed); for every epoch, for every batch:
    # forward, softmax_cross_entropy, backward, then W -= lr * dW and b -= lr * db.
    # Record the loss of the full training set once per epoch (one extra forward pass).
    raise NotImplementedError("train")


def accuracy(params, X, y):
    """Given."""
    return float((forward(params, X)[0].argmax(axis=1) == y).mean())
