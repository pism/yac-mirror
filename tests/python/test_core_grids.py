#!/usr/bin/env python3

# Copyright (c) 2024 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

##
# @file test_core_grids.py
# @test
# test the grid contructors in the core API

try:
    from mpi4py import MPI  # calls MPI_Init with some special treatments
except:
    pass

from yac.core import (BasicGrid,
                      yac_location,
                      lonlat2xyz,
                      )
import numpy as np
import sys
try:
    import uxarray as ux
    ux_found = True
except ModuleNotFoundError:
    ux_found = False
    print("UXArray not found! Skipping `from_uxgrid`.")

grid_dir = sys.argv[1]

reg_grid = BasicGrid.reg_2d_new("reg_grid",
                                np.linspace(-2, 2, 20),
                                np.linspace(-1.5, 1.5, 20))

icon_grid, icon_cell_field = BasicGrid.read_icon(grid_dir+"icon_grid_0030_R02B03_G.nc",
                                                 "icon")

if ux_found:
    grid = ux.open_grid(grid_dir+"icon_grid_0030_R02B03_G.nc")
    icon_uxgrid = BasicGrid.from_uxgrid("icon_uxgrid", grid, def_edges=False)
    icon_uxgrid.add_coordinates(
        yac_location.YAC_LOC_CELL,
        np.deg2rad(grid.face_lon),
        np.deg2rad(grid.face_lat)
    )

# How to test read_scrip ?!
