#!/usr/bin/env python3

# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

import numpy as np
from yac import Action, Field, Location, Reg2dGrid, TimeUnit, YAC


class MLCoupler:
    """Encapsulates YAC setup and exchange for the ml_predictor component."""

    def __init__(self, component_name="ml_predictor"):
        """Initialize the YAC coupler for the ml_predictor component."""
        self.component_name = component_name
        self.yac = YAC()
        self.comp = self.yac.def_comp(self.component_name)
        self.temp_field = None
        self.heat_flux_field = None
        if self.comp.comp_comm.size > 1:
            raise RuntimeError("ml_predictor must run in a single process")

    def setup(self, grid_name, x_vertices, y_vertices):
        """Define the grid and fields for the ml_predictor component."""
        grid = Reg2dGrid(grid_name, x_vertices, y_vertices,
                         cyclic=[False, False])

        # Compute the cell centers from the vertex coordinates
        x_centers = 0.5 * (x_vertices[:-1] + x_vertices[1:])
        y_centers = 0.5 * (y_vertices[:-1] + y_vertices[1:])

        # Define the points for the grid cells where the fields will be defined
        points = grid.def_points(Location.CELL, x_centers, y_centers)

        # Define the fields for temperature input and heat flux prediction
        self.temp_field = Field.create(
            "temperature", self.comp, points,
            collection_size=1, timestep="1", timeunit=TimeUnit.SECOND)

        self.heat_flux_field = Field.create(
            "heat_flux", self.comp, points,
            collection_size=1, timestep="1", timeunit=TimeUnit.SECOND)

        # Finalize the component definition
        # This is a collective operation and must be called by all processes.
        # It computes the interpolation weights and sets up communication
        # patterns for the exchange of data between the coupled components.
        self.yac.enddef()

    def has_data(self):
        return self.temp_field.action != Action.OUT_OF_BOUND

    @property
    def datetime(self):
        """Return the current datetime of the next exchange
           (temperature is used as a reference)."""
        return self.temp_field.datetime

    def recv_temperature(self):
        """Receive the temperature field from the Fortran component."""
        temperature, info = self.temp_field.get()
        return temperature.ravel(), info

    def send_heat_flux(self, heat_flux):
        """Send the predicted heat flux back to the Fortran component."""
        # Send the predicted heat flux back to the Fortran component
        self.heat_flux_field.put(heat_flux.reshape(1, -1))

    def finalize(self):
        """Finalize the YAC coupler and clean up resources."""
        if self.yac is not None:
            self.yac.cleanup()
            self.yac = None
