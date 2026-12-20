"""Given: two loss surfaces to walk down.

round(x)   = x0^2 + x1^2          a round bowl: the gradient points at the minimum
narrow(x)  = x0^2 + 10 * x1^2     a narrow valley: steep across, flat along it
The minimum of both is (0, 0) with value 0.
"""
import numpy as np


def round_bowl(x):
    return float(x[0] ** 2 + x[1] ** 2)


def round_grad(x):
    return np.array([2 * x[0], 2 * x[1]])


def narrow(x):
    return float(x[0] ** 2 + 10 * x[1] ** 2)


def narrow_grad(x):
    return np.array([2 * x[0], 20 * x[1]])


START = np.array([-4.0, 1.5])
