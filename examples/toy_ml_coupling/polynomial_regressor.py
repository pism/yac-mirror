#!/usr/bin/env python3

# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

"""
Simple polynomial regression model used by the ml_train/ml_predict example
scripts.

The model is intentionally implemented using only NumPy (no external ML
libraries such as scikit-learn, PyTorch or TensorFlow are required), but its
interface loosely follows common ML frameworks so that it can easily be
replaced with a more sophisticated model:

  - fit / predict           for training and inference
  - evaluate                for computing error metrics on given data
  - state_dict / load_state_dict, save / load
                             for persisting a trained model to disk
"""

import numpy as np


class PolynomialRegressor:
    """Least-squares polynomial regression without external ML libraries."""

    MAX_DEGREE = 10

    def __init__(self, degree=2):
        assert degree <= self.MAX_DEGREE, (
            f"Provided {degree=} can lead to condition problems; "
            f"please use maximum degree {self.MAX_DEGREE}"
        )
        self.degree = degree
        self.coefficients = None

    def _features(self, x):
        """Build polynomial feature matrix [1, x, x^2, ..., x^degree]."""
        return np.column_stack([x ** d for d in range(self.degree + 1)])

    def fit(self, x, y):
        """Fit model using numpy least-squares."""
        features = self._features(x.ravel())
        self.coefficients, _, _, _ = np.linalg.lstsq(features, y.ravel(),
                                                      rcond=None)
        return self

    def predict(self, x):
        """Apply the trained model."""
        if self.coefficients is None:
            return np.zeros_like(x.ravel())
        features = self._features(x.ravel())
        return features @ self.coefficients

    def __call__(self, x):
        return self.predict(x)

    def evaluate(self, x, y):
        """
        Compute regression error metrics of the model on given data.

        @param[in] x Input values
        @param[in] y Target values corresponding to `x`

        @return dict with "mse", "rmse" and "mae" of the model predictions
                with respect to the given targets `y`
        """
        errors = self.predict(x) - y.ravel()
        mse = float(np.mean(errors ** 2))
        return {
            "mse": mse,
            "rmse": float(np.sqrt(mse)),
            "mae": float(np.mean(np.abs(errors))),
        }

    def state_dict(self):
        """Return the model parameters as a plain dict."""
        return {"degree": self.degree, "coefficients": self.coefficients}

    def load_state_dict(self, state):
        """Restore the model parameters from a dict produced by `state_dict`."""
        self.degree = state["degree"]
        self.coefficients = state["coefficients"]

    def save(self, path):
        """Save the trained model parameters to `path` (NumPy .npz format)."""
        np.savez(path, degree=self.degree, coefficients=self.coefficients)

    @classmethod
    def load(cls, path):
        """Load a model previously saved with `save`."""
        data = np.load(path)
        model = cls(degree=int(data["degree"]))
        model.coefficients = data["coefficients"]
        return model
