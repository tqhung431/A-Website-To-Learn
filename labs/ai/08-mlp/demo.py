"""Linear model against a hidden layer on the spirals, with a picture in the terminal."""
import numpy as np

from data import spiral
from mlp import accuracy, forward, train

X, y = spiral()
Xt, yt = spiral(seed=1)
print("300 points, 3 classes, 2 features\n")
print("  model         params  train acc  test acc  final loss")
for sizes, epochs in (([2, 3], 300), ([2, 16, 3], 1000), ([2, 64, 3], 1000), ([2, 64, 64, 3], 1000)):
    p, losses = train(X, y, sizes, lr=1.0 if len(sizes) < 4 else 0.3, epochs=epochs)
    n = sum(W.size + b.size for W, b in p)
    name = "-".join(map(str, sizes))
    print(f"  {name:<12} {n:6d}  {accuracy(p, X, y):9.1%}  {accuracy(p, Xt, yt):8.1%}  {losses[-1]:10.3f}")
    if sizes == [2, 64, 3]:
        best = p

print("\nwhat 2-64-3 predicts over the plane (· + o = class A B C; letters = training points):")
xs = np.linspace(-1, 1, 48)
ys = np.linspace(1, -1, 22)
grid = np.array([[a, b] for b in ys for a in xs])
pred = forward(best, grid)[0].argmax(axis=1).reshape(len(ys), len(xs))
canvas = [["·+o"[c] for c in row] for row in pred]
for (a, b), c in zip(X, y):
    i = int(round((1 - b) / 2 * (len(ys) - 1)))
    j = int(round((a + 1) / 2 * (len(xs) - 1)))
    canvas[i][j] = "ABC"[c]
print("\n".join("  " + "".join(r) for r in canvas))
