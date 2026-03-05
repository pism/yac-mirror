#!/usr/bin/env python3

# Copyright (c) 2024 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

##
# @file test_core_grids.py
# @test
# test the grid contructors in the core API

try:
    # Initialize MPI if available; ignore errors if not.
    from mpi4py import MPI
except Exception:
    pass

# Core YAC grid utilities
from yac.core import (
    BasicGrid,
    yac_location,
    lonlat2xyz,
)

import numpy as np
import sys

# Optional UXArray support
try:
    import uxarray as ux
    ux_found = True
except ModuleNotFoundError:
    ux_found = False
    print("UXArray not found! Skipping `from_uxgrid`.")

# Path to directory containing ICON grid files (first command‑line argument)
grid_dir = sys.argv[1]

# ----------------------------------------------------------------------
# 1. Create a simple regular latitude‑longitude grid for testing
# ----------------------------------------------------------------------
reg_grid = BasicGrid.reg_2d_new(
    "reg_grid",
    np.linspace(-2, 2, 20),   # longitude coordinates
    np.linspace(-1.5, 1.5, 20)  # latitude coordinates
)

# ----------------------------------------------------------------------
# 2. Load the ICON grid from NetCDF files
# ----------------------------------------------------------------------
icon_grid, icon_cell_field = BasicGrid.read_icon(
    grid_dir + "icon_grid_0030_R02B03_G.nc",
    "icon"
)

# ----------------------------------------------------------------------
# 3. If UXArray is available, create a YAC grid from the UXArray grid
# ----------------------------------------------------------------------
if ux_found:
    # Open the same NetCDF file with UXArray
    ux_grid = ux.open_grid(grid_dir + "icon_grid_0030_R02B03_G.nc")

    # Convert to a YAC BasicGrid (edges are not defined here)
    icon_uxgrid = BasicGrid.from_uxgrid("icon_uxgrid", ux_grid, def_edges=False)

    # Attach geographic coordinates (radians) to each cell
    icon_uxgrid.add_coordinates(
        yac_location.YAC_LOC_CELL,
        np.deg2rad(ux_grid.face_lon),
        np.deg2rad(ux_grid.face_lat)
    )

# ----------------------------------------------------------------------
# 4. Generate a dummy SCRIP grid, read it back, then clean up files
# ----------------------------------------------------------------------
try:
    from write_dummy_scrip_grid import write_dummy_scrip_grid_file
    import os

    # Create temporary SCRIP files (grid, mask)
    write_dummy_scrip_grid_file(
        "dummy_scrip",               # grid name prefix
        "dummy_scrip.nc",            # output grid file
        "dummy_scrip_mask.nc",       # output mask file
        True,                        # generate a mask
        180,                         # number of longitudes
        90,                          # number of latitudes
        (0, 360),                    # longitude bounds
        (-90, 90)                    # latitude bounds
    )

    # Read the created SCRIP grid into a YAC BasicGrid
    scrip_grid = BasicGrid.read_scrip(
        "dummy_scrip.nc",
        "dummy_scrip_mask.nc",
        "dummy_scrip",
        "dummy_scrip"
    )

    # Remove the temporary files
    os.remove("dummy_scrip.nc")
    os.remove("dummy_scrip_mask.nc")
except ImportError:
    print("Cannot write dummy scrip! Skipping `read_scrip`.")
