"""Given: a neuron and a small network built from Values, to train with your autograd."""
import random

from autograd import Value


class Neuron:
    def __init__(self, n_in, rng, act="tanh"):
        self.w = [Value(rng.uniform(-1, 1)) for _ in range(n_in)]
        self.b = Value(0.0)
        self.act = act

    def __call__(self, x):
        z = sum((wi * xi for wi, xi in zip(self.w, x)), self.b)
        return z.tanh() if self.act == "tanh" else z

    def params(self):
        return self.w + [self.b]


class MLP:
    """Layers of neurons; the last layer is linear."""

    def __init__(self, sizes, seed=0):
        rng = random.Random(seed)
        self.layers = [
            [Neuron(a, rng, "tanh" if i < len(sizes) - 2 else "linear") for _ in range(b)]
            for i, (a, b) in enumerate(zip(sizes, sizes[1:]))
        ]

    def __call__(self, x):
        for layer in self.layers:
            x = [n(x) for n in layer]
        return x[0] if len(x) == 1 else x

    def params(self):
        return [p for layer in self.layers for n in layer for p in n.params()]


def train(model, xs, ys, steps=200, lr=0.05):
    """Mean squared error, plain gradient descent. Returns the loss before each step."""
    losses = []
    for _ in range(steps):
        preds = [model(x) for x in xs]
        loss = sum(((p - y) ** 2 for p, y in zip(preds, ys)), Value(0.0)) / len(xs)
        for p in model.params():
            p.grad = 0.0
        loss.backward()
        for p in model.params():
            p.data -= lr * p.grad
        losses.append(loss.data)
    return losses
