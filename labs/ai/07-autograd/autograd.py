"""Lab 4.1: automatic differentiation for scalars, the idea inside every deep learning library.

A Value remembers the operation that made it and its inputs. backward() walks that graph from the
output to the inputs and applies the chain rule once per node: each operation only has to know
its own local derivative.
"""
import math


class Value:
    def __init__(self, data, parents=(), op=""):
        """Given."""
        self.data = float(data)
        self.grad = 0.0
        self._parents = parents
        self._op = op
        self._backward = lambda: None  # moves self.grad into the parents' .grad

    def __repr__(self):
        return f"Value({self.data:.4g}, grad={self.grad:.4g})"

    @staticmethod
    def _wrap(x):
        return x if isinstance(x, Value) else Value(x)

    # --- the operations you write: forward value, plus a _backward closure ---

    def __add__(self, other):
        other = Value._wrap(other)
        out = Value(self.data + other.data, (self, other), "+")
        # TODO: d(out)/d(self) = 1 and d(out)/d(other) = 1. Write
        # def _backward():
        # self.grad += out.grad
        # other.grad += out.grad
        # out._backward = _backward
        # Always += (a value used twice gets the sum of both contributions), never =.
        raise NotImplementedError("__add__")
        return out

    def __mul__(self, other):
        other = Value._wrap(other)
        out = Value(self.data * other.data, (self, other), "*")
        # TODO: d(out)/d(self) = other.data, d(out)/d(other) = self.data (times out.grad).
        raise NotImplementedError("__mul__")
        return out

    def __pow__(self, k):
        """self ** k for a plain number k."""
        assert isinstance(k, (int, float)), "only number powers"
        out = Value(self.data**k, (self,), f"**{k}")
        # TODO: d(x^k)/dx = k x^(k-1).
        raise NotImplementedError("__pow__")
        return out

    def exp(self):
        out = Value(math.exp(self.data), (self,), "exp")
        # TODO: d(e^x)/dx = e^x, which is out.data.
        raise NotImplementedError("exp")
        return out

    def log(self):
        out = Value(math.log(self.data), (self,), "log")
        # TODO: d(ln x)/dx = 1 / x.
        raise NotImplementedError("log")
        return out

    def relu(self):
        out = Value(max(0.0, self.data), (self,), "relu")
        # TODO: the derivative is 1 where the input was > 0, else 0.
        raise NotImplementedError("relu")
        return out

    def tanh(self):
        t = math.tanh(self.data)
        out = Value(t, (self,), "tanh")
        # TODO: d(tanh x)/dx = 1 - tanh(x)^2.
        raise NotImplementedError("tanh")
        return out

    def backward(self):
        """Fill .grad of every Value this one depends on, with d(self)/d(that value).

        Order matters: a node may pass its gradient on only after every node that uses it has
        added its share. A topological order (inputs before outputs), walked backwards, does that.
        """
        # TODO: build the order with a depth-first search: visit(v) visits v's parents first, then
        # appends v (keep a set of visited ids so shared nodes are added once). Then set
        # self.grad = 1.0 and call v._backward() for v in reversed(order).
        raise NotImplementedError("backward")

    # --- given: the rest, built from the operations above ---

    def __neg__(self):
        return self * -1

    def __sub__(self, other):
        return self + (-Value._wrap(other))

    def __truediv__(self, other):
        return self * Value._wrap(other) ** -1

    def __radd__(self, other):
        return self + other

    def __rmul__(self, other):
        return self * other

    def __rsub__(self, other):
        return Value._wrap(other) - self

    def __rtruediv__(self, other):
        return Value._wrap(other) / self
