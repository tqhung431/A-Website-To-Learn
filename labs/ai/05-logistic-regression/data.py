"""Given: simulated pre-orders from the Cà phê Mây app, labelled 1 when nobody came to pick up.

(Simulated for this track, with pay-at-the-counter orders included, so no-shows are more common
than in the BA track's pilot, where every order was paid in the app.)

Columns of X:
  0  lead time in minutes between ordering and the chosen pickup slot (5 to 180)
  1  first order of this customer (0/1)
  2  paid in the app (0/1); otherwise pays at the counter
  3  distance from the customer to the shop in km (0.1 to 8)
"""
import numpy as np

FEATURES = ["đặt trước (phút)", "đơn đầu tiên", "trả qua app", "khoảng cách (km)"]
LOGIT_W = np.array([-3.3, 0.012, 1.0, -2.0, 0.25])  # bias first: used to simulate only


def orders(n, seed):
    rng = np.random.default_rng(seed)
    lead = np.clip(rng.gamma(2.0, 20.0, n), 5, 180)
    first = (rng.random(n) < 0.25).astype(float)
    paid = (rng.random(n) < 0.7).astype(float)
    dist = np.clip(rng.gamma(2.0, 1.2, n), 0.1, 8)
    X = np.column_stack([lead, first, paid, dist])
    p = 1 / (1 + np.exp(-(LOGIT_W[0] + X @ LOGIT_W[1:])))
    y = (rng.random(n) < p).astype(float)
    return X, y


def split():
    """Given: 3 000 orders to train on and 2 000 later ones to test on."""
    return orders(3000, seed=11), orders(2000, seed=12)
