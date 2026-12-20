"""Given: standardize with the training set's numbers and add the bias column."""
import numpy as np


class Scaler:
    def __init__(self, X):
        self.mean = X.mean(axis=0)
        self.std = np.where(X.std(axis=0) == 0, 1.0, X.std(axis=0))

    def __call__(self, X):
        return np.column_stack([np.ones(len(X)), (X - self.mean) / self.std])
