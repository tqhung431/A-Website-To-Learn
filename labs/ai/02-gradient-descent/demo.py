"""Gradient descent on the narrow valley with several learning rates, then momentum."""
from bowls import START, narrow, narrow_grad
from descent import gradient_descent, momentum_descent, numerical_grad

print("f(x) = x0^2 + 10 x1^2, start", START.tolist(), " f =", narrow(START))
print("gradient at the start: exact", narrow_grad(START).tolist(), " numerical",
      [round(float(g), 6) for g in numerical_grad(narrow, START)])
print("\n   lr      after 10 steps   after 60 steps")
for lr in (0.01, 0.05, 0.09, 0.1, 0.11):
    p = gradient_descent(narrow_grad, START, lr, 60)
    print(f"  {lr:<5}  {narrow(p[10]):14.4g}   {narrow(p[-1]):14.4g}")
p = momentum_descent(narrow_grad, START, 0.02, 0.8, 60)
q = gradient_descent(narrow_grad, START, 0.02, 60)
print(f"\nlr 0.02, 60 steps: plain {narrow(q[-1]):.3g}, with momentum 0.8 {narrow(p[-1]):.3g}")
