import math
import unittest

from autograd import Value
from neuron import MLP, train


def numeric(f, xs, i, eps=1e-6):
    up = list(xs)
    dn = list(xs)
    up[i] += eps
    dn[i] -= eps
    return (f(*up) - f(*dn)) / (2 * eps)


class TestOps(unittest.TestCase):
    def check(self, f, xs):
        vs = [Value(x) for x in xs]
        out = f(*vs)
        out.backward()
        plain = lambda *a: f(*[Value(v) for v in a]).data
        self.assertAlmostEqual(out.data, plain(*xs))
        for i, v in enumerate(vs):
            self.assertAlmostEqual(v.grad, numeric(plain, xs, i), places=5, msg=f"input {i}")

    def test_add_mul(self):
        self.check(lambda a, b: a * b + a, [2.0, -3.0])

    def test_pow_div_sub(self):
        self.check(lambda a, b: (a - b) ** 2 / b, [1.5, 4.0])

    def test_exp_log(self):
        self.check(lambda a, b: (a * b).exp() + (a + 3).log(), [0.5, -1.2])

    def test_relu_tanh(self):
        self.check(lambda a, b: a.relu() * b.tanh() + b.relu(), [1.3, -0.7])

    def test_value_used_twice(self):
        a = Value(3.0)
        b = a * a + a  # db/da = 2a + 1 = 7
        b.backward()
        self.assertEqual(a.grad, 7.0)

    def test_shared_subexpression(self):
        x = Value(0.5)
        h = x.tanh()
        y = h * h + h.exp()
        y.backward()
        t = math.tanh(0.5)
        self.assertAlmostEqual(x.grad, (2 * t + math.exp(t)) * (1 - t * t))

    def test_softmax_cross_entropy(self):
        def ce(a, b, c):
            m = [a.exp(), b.exp(), c.exp()]
            return -(m[1] / (m[0] + m[1] + m[2])).log()

        self.check(ce, [0.2, 1.0, -0.4])


class TestTraining(unittest.TestCase):
    def test_learns_xor(self):
        xs = [[0, 0], [0, 1], [1, 0], [1, 1]]
        ys = [-1, 1, 1, -1]
        model = MLP([2, 4, 1], seed=1)
        losses = train(model, xs, ys, steps=300, lr=0.1)
        self.assertLess(losses[-1], 0.05)
        self.assertTrue(all((model(x).data > 0) == (y > 0) for x, y in zip(xs, ys)))
