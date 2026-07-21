#!/usr/bin/env python3

# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

"""
Training script for the ml_predictor component coupled to a simulation
component via YAC.

This Python component illustrates how an ML model can be integrated into
a coupled simulation. From the perspective of the ML developer, the
coupled model simply provides input data and consumes the model
predictions, independent of how the other model components are
implemented (e.g., as large Fortran-based Earth system models).

This script implements the following ML workflow:

  1. Receive input data (temperature) from the other component
  2. Collect training samples over the leading `--train-steps` timesteps
  3. Train a simple regression model (NumPy only, no external ML libraries)
  4. Evaluate the trained model on the remaining, held-out timesteps
  5. Save the trained model to disk, so it can be used for inference by
     ml_predict.py in a separate, later run

The model learns to approximate: H(T) = 0.5*T + 0.01*T^2
using polynomial features and least-squares regression.

See ml_predict.py for the corresponding inference-only script.
"""

import argparse
import logging

import numpy as np

from ml_coupler import MLCoupler
from polynomial_regressor import PolynomialRegressor


def parse_args():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--model-path", default="ml_model.npz",
        help="Path the trained model is written to (default: %(default)s)")
    parser.add_argument(
        "--degree", type=int, default=2,
        help="Degree of the polynomial regression model "
             "(default: %(default)s)")
    parser.add_argument(
        "--train-steps", type=int, default=5,
        help="Number of leading timesteps used to collect training "
             "samples before fitting the model. All remaining timesteps "
             "are used to evaluate the trained model (default: %(default)s)")
    return parser.parse_args()


def main():
    args = parse_args()

    # -------------------------------------------------------------------
    # Coupler initialization
    # -------------------------------------------------------------------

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

    # -------------------------------------------------------------------
    # Coupling setup
    # -------------------------------------------------------------------

    # Grid definition of a regular 2D grid covering the domain the ML model
    # is trained on. It does not have to match the grid of the simulation
    # component.
    #
    # Dimensions: 10 vertices in x (0-45 degree E), 5 vertices in y
    # (0-20 degree N)
    # (Note: YAC requires angles in radians, so we convert degrees to
    #  radians here.)
    num_x = 10
    num_y = 5
    x_vertices = np.deg2rad(np.linspace(0, 45, num_x, endpoint=True))
    y_vertices = np.deg2rad(np.linspace(0, 20, num_y, endpoint=True))

    # Setup of the coupling
    # - registers the grid
    # - defines the fields required for the coupling
    #   (temperature input, heat flux prediction)
    # - computes the interpolation weights and sets up communication
    #   patterns required for the exchange of data between the coupled
    #   components
    coupler.setup("ml_grid", x_vertices, y_vertices)

    # ensure that the run is configured for training (one-way coupling)
    assert not coupler.heat_flux_is_coupled, (
        "This script is intended for training only (one-way coupling). "
        "Please use ml_predict.py for inference (two-way coupling).")

    # -------------------------------------------------------------------
    # ML training/evaluation workflow
    # -------------------------------------------------------------------

    model = PolynomialRegressor(degree=args.degree)

    # Storage for training and evaluation data
    train_temperatures = []
    train_targets = []
    eval_temperatures = []
    eval_targets = []

    # Run the main loop until the end of the simulation is reached (defined
    # by the start_date and end_date in the input YAML file).
    step = 0
    while coupler.has_data():
        step += 1

        logger.info(f"Step {step:3d} "
                    f"Time {coupler.datetime}: "
                    f"Waiting for data...")

        # Receive temperature from Fortran
        temperature = coupler.recv_temperature()
        if temperature is None:
            continue

        # Compute the "true" target using the known relationship. In a
        # real scenario, this would come from observations or a
        # high-fidelity model. Here we use: H = 0.5*T + 0.01*T^2
        target = 0.5 * temperature + 0.01 * temperature ** 2

        if step <= args.train_steps:
            # --- Training phase ---
            train_temperatures.append(temperature.copy())
            train_targets.append(target.copy())

            if step == args.train_steps:
                # Train the model on all collected data
                all_T = np.concatenate(train_temperatures)
                all_H = np.concatenate(train_targets)
                model.fit(all_T, all_H)
                metrics = model.evaluate(all_T, all_H)
                coeff_str = np.array2string(model.coefficients, precision=3)
                logger.info(
                    f"Model trained on {len(all_T)} samples "
                    f"(coefficients: {coeff_str}, "
                    f"train RMSE={metrics['rmse']:.4f})")

            phase = "train"

        else:
            # --- Evaluation phase ---
            # Ground truth is only available here because this toy example
            # knows the underlying relationship; it is used to monitor the
            # quality of the trained model before it is used for real
            # inference (see ml_predict.py). A production setup would
            # instead evaluate against held-out observations collected
            # beforehand.
            eval_temperatures.append(temperature.copy())
            eval_targets.append(target.copy())
            phase = "eval"

        logger.info(f"Step {step:3d} ({phase}): "
                    f"T_mean={temperature.mean():.3f}  ")

    # -------------------------------------------------------------------
    # Evaluation summary
    # -------------------------------------------------------------------

    if eval_targets:
        all_T = np.concatenate(eval_temperatures)
        all_H = np.concatenate(eval_targets)
        metrics = model.evaluate(all_T, all_H)
        logger.info(
            f"Evaluation on {len(all_T)} held-out samples: "
            f"RMSE={metrics['rmse']:.4f}  MAE={metrics['mae']:.4f}")
    else:
        logger.warning(
            "No held-out timesteps were available to evaluate the trained "
            "model; increase the simulation duration or reduce "
            "--train-steps.")

    # -------------------------------------------------------------------
    # Save the trained model for later use by ml_predict.py
    # -------------------------------------------------------------------

    model.save(args.model_path)
    logger.info(f"Saved trained model to {args.model_path}")

    # Finalize the coupler and clean up resources
    coupler.finalize()

    logger.info("Finished")


if __name__ == "__main__":
    main()
