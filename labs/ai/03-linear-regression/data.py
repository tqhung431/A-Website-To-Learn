"""Given: one simulated year of daily sales at one Cà phê Mây shop.

Columns of X: temperature (°C, 22 to 37), rain (0/1), weekend (0/1), promotion (0/1).
y: cups sold that day. The simulation uses
    cups = 120 + 6 * temperature - 25 * rain + 40 * weekend + 30 * promotion + noise (sd 12),
so a good model should find numbers close to these. Real data never tells you its formula.
"""
import numpy as np

FEATURES = ["nhiệt độ (°C)", "mưa", "cuối tuần", "khuyến mãi"]
TRUE_W = np.array([120.0, 6.0, -25.0, 40.0, 30.0])  # bias first


def year(seed=2027):
    rng = np.random.default_rng(seed)
    day = np.arange(365)
    temp = 29.5 + 6 * np.sin(2 * np.pi * (day - 80) / 365) + rng.normal(0, 1.5, 365)
    temp = np.clip(temp, 22, 37)
    rain = (rng.random(365) < 0.25 + 0.25 * (np.sin(2 * np.pi * (day - 150) / 365) > 0)).astype(float)
    weekend = (day % 7 >= 5).astype(float)
    promo = (rng.random(365) < 0.15).astype(float)
    X = np.column_stack([temp, rain, weekend, promo])
    y = TRUE_W[0] + X @ TRUE_W[1:] + rng.normal(0, 12, 365)
    return X, np.round(y)
