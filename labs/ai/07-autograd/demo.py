"""The chain rule by hand on one expression, then a small network learning XOR."""
from autograd import Value
import random

from neuron import MLP, Neuron, train

x, w, b = Value(2.0), Value(-0.5), Value(0.3)
z = w * x + b
y = z.tanh()
y.backward()
print("y = tanh(w x + b) with x = 2, w = -0.5, b = 0.3")
print(f"  z = {z.data:.3f}, y = {y.data:.4f}")
print(f"  dy/dz = 1 - tanh(z)^2 = {z.grad:.4f}")
print(f"  dy/dw = dy/dz * x = {w.grad:.4f}   dy/dx = dy/dz * w = {x.grad:.4f}   dy/db = {b.grad:.4f}")

xs = [[0, 0], [0, 1], [1, 0], [1, 1]]
ys = [-1, 1, 1, -1]
single = Neuron(2, random.Random(0), act="tanh")


class One:
    def __call__(self, x):
        return single(x)

    def params(self):
        return single.params()


l1 = train(One(), xs, ys, steps=300, lr=0.1)
model = MLP([2, 4, 1], seed=1)
l2 = train(model, xs, ys, steps=300, lr=0.1)
print("\nXOR: output 1 when exactly one input is 1")
print(f"  one neuron        loss {l1[0]:.3f} -> {l1[-1]:.3f}  (a straight line cannot separate XOR)")
print(f"  2-4-1 network     loss {l2[0]:.3f} -> {l2[-1]:.2g}  ({len(model.params())} parameters)")
for x, y in zip(xs, ys):
    print(f"    {x} -> {model(x).data:+.3f}  (want {y:+d})")
