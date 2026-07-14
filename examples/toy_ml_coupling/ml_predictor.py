#!/usr/bin/env python3

# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

"""
ML predictor component coupled to a simulation component via YAC.

This Python component illustrates how an ML model can be integrated into
a coupled simulation. From the perspective of the ML developer, the
coupled model simply provides input data and consumes the model
predictions, independent of how the other model components are
implemented (e.g., as large Fortran-based Earth system models).

This component implements the following ML workflow:

  1. Receive input data (temperature) from other component
  2. Collect training samples over several timesteps
  3. Train a simple regression model (NumPy only, no external ML libraries)
  4. Apply the trained model for inference in subsequent timesteps
  5. Send predictions (heat flux) back to the other component

The model learns to approximate: H(T) = 0.5*T + 0.01*T^2
using polynomial features and least-squares regression.

"""

import numpy as np
import logging
from ml_coupler import MLCoupler


# ---------------------------------------------------------------------------
# Simple ML model using only numpy
# ---------------------------------------------------------------------------

class PolynomialRegressor:
    """Least-squares polynomial regression without external ML libraries."""

    def __init__(self, degree=2):
        MAX_DEGREE = 10
        assert degree <= MAX_DEGREE, (
            f"Provided {degree=} can lead to condition problems; "
            f"please use maximum degree {MAX_DEGREE}"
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

    def predict(self, x):
        """Apply the trained model."""
        if self.coefficients is None:
            return np.zeros_like(x.ravel())
        features = self._features(x.ravel())
        return features @ self.coefficients

# -----------------------------------------------------------------------------
# Coupler initialization
# -----------------------------------------------------------------------------

# Initialize the coupler for the ml_predictor component
# - collective operation for all processes)
# - coupler initialises MPI
# - coupler internally splits the MPI_COMM_WORLD communicator into
#   sub-communicators for each component
# - registers the ml_predictor component with coupler
component_name = "ml_predictor"
coupler = MLCoupler(component_name=component_name)

logging.basicConfig(level=logging.INFO,
                    format=f" [{component_name}]: %(message)s")
logger = logging.getLogger(component_name)

# ---------------------------------------------------------------------------
# Coupling setup
# ---------------------------------------------------------------------------

# Grid definition of a regular 2D grid covering the domain the ML model is
# trained on. It does not have to match the grid of the simulation component.
#
# Dimensions: 10 vertices in x (0–45 degree E), 5 vertices in y (0–20 degree N)
# (Note: YAC requires angles in radians, so we convert degrees to radians here.)
num_x = 10
num_y = 5
x_vertices = np.deg2rad(np.linspace(0, 45, num_x, endpoint=True))
y_vertices = np.deg2rad(np.linspace(0, 20, num_y, endpoint=True))

# Setup of the coupling
# - registers the grid
# - defines the fields required for the coupling
#   (temperature input, heat flux prediction)
# - computes the interpolation weights and sets up communication patterns
#   required for the exchange of data between the coupled components
coupler.setup("ml_grid", x_vertices, y_vertices)

# ---------------------------------------------------------------------------
# ML workflow
# ---------------------------------------------------------------------------

TRAINING_STEPS = 5
model = PolynomialRegressor(degree=2)

# Storage for training data
train_temperatures = []
train_targets = []

# Run the main loop until the end of the simulation is reached (defined by
# the start_date and end_date in the input YAML file).
step = 0
while coupler.has_data():
    step += 1

    logger.info(f"Step {step:3d} "
                f"Time {coupler.datetime}: "
                f"Waiting for data...")

    # Receive temperature from Fortran
    result = coupler.recv_temperature()
    if result is None:
        continue
    temperature = result

    if step <= TRAINING_STEPS:
        # --- Training phase ---
        # Compute the "true" target using the known relationship
        # In a real scenario, this would come from observations or a
        # high-fidelity model. Here we use: H = 0.5*T + 0.01*T^2
        target = 0.5 * temperature + 0.01 * temperature ** 2
        train_temperatures.append(temperature.copy())
        train_targets.append(target.copy())

        if step == TRAINING_STEPS:
            # Train the model on all collected data
            all_T = np.concatenate(train_temperatures)
            all_H = np.concatenate(train_targets)
            model.fit(all_T, all_H)
            coeff_str = np.array2string(model.coefficients, precision=3)
            logger.info(
                f"Model trained on {len(all_T)} samples "
                f"(coefficients: {coeff_str})")

        # During training, send the exact target
        heat_flux = target

    else:
        # --- Inference phase ---
        heat_flux = model.predict(temperature)

    phase = "train" if step <= TRAINING_STEPS else "infer"
    logger.info(f"Step {step:3d} ({phase}): "
                f"T_mean={temperature.mean():.3f}  "
                f"H_pred={heat_flux.mean():.3f}")

    # Send prediction back to Fortran
    coupler.send_heat_flux(heat_flux)

# Finalize the coupler and clean up resources
coupler.finalize()

logger.info("Finished")
