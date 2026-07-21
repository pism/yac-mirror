#!/usr/bin/env python3

# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

"""
Prediction (inference) script for the ml_predictor component coupled to a
simulation component via YAC.

This is the deployment counterpart of ml_train.py: it loads a model that
was previously trained and evaluated by ml_train.py and applies it to
predict heat flux from the temperature it receives at every timestep. It
performs no training and, unlike ml_train.py, has no access to the ground
truth, matching how a trained model would be used in a real coupled
simulation.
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
        help="Path of the trained model produced by ml_train.py "
             "(default: %(default)s)")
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

    # Load the model trained by ml_train.py
    model = PolynomialRegressor.load(args.model_path)
    logger.info(f"Loaded trained model from {args.model_path} "
                f"(degree={model.degree})")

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

    # Inference is only useful if the prediction is actually sent back to
    # the simulation component; unlike the training run, ml_predict.py is
    # expected to always be run with a two-way coupling configuration.
    assert coupler.heat_flux_is_coupled, (
        "heat_flux is not coupled; ml_predict.py must be run with a "
        "two-way coupling configuration")

    # -------------------------------------------------------------------
    # ML inference workflow
    # -------------------------------------------------------------------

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

        # Apply the trained model
        heat_flux = model.predict(temperature)

        logger.info(f"Step {step:3d}: "
                    f"T_mean={temperature.mean():.3f}  "
                    f"H_pred={heat_flux.mean():.3f}")

        # Send prediction back to Fortran
        coupler.send_heat_flux(heat_flux)

    # Finalize the coupler and clean up resources
    coupler.finalize()

    logger.info("Finished")


if __name__ == "__main__":
    main()
