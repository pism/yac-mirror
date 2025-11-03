#!/usr/bin/env python3

# Copyright (c) 2025 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

##
# @file write_dummy_scrip_grid.py
# @test
# utility for writing a dummy scrip file

from netCDF4 import Dataset
import numpy as np

def write_dummy_scrip_grid_file(grid_name, grid_filename, mask_filename,
                                with_corners, num_lon, num_lat,
                                lon_range, lat_range):
    """
    Vectorized Python version of write_dummy_scrip_grid_file using netCDF4
    """

    # ========== GRID FILE ==========
    nc = Dataset(grid_filename, "w", format="NETCDF4")

    # Dimensions
    if with_corners:
        nc.createDimension(f"crn_{grid_name}", 4)
    nc.createDimension(f"x_{grid_name}", num_lon)
    nc.createDimension(f"y_{grid_name}", num_lat)

    # Variable names
    cla_var_name = f"{grid_name}.cla"
    clo_var_name = f"{grid_name}.clo"
    lat_var_name = f"{grid_name}.lat"
    lon_var_name = f"{grid_name}.lon"

    degree = "degree"
    title = "This is a reg lon-lat dummy grid"

    # Variables
    if with_corners:
        var_cla = nc.createVariable(cla_var_name, "f8",
                                    (f"crn_{grid_name}", f"y_{grid_name}", f"x_{grid_name}"))
        var_cla.units = degree
        var_cla.title = title

        var_clo = nc.createVariable(clo_var_name, "f8",
                                    (f"crn_{grid_name}", f"y_{grid_name}", f"x_{grid_name}"))
        var_clo.units = degree
        var_clo.title = title

    var_lat = nc.createVariable(lat_var_name, "f8",
                                (f"y_{grid_name}", f"x_{grid_name}"))
    var_lat.units = degree
    var_lat.title = title

    var_lon = nc.createVariable(lon_var_name, "f8",
                                (f"y_{grid_name}", f"x_{grid_name}"))
    var_lon.units = degree
    var_lon.title = title

    # ===== Vectorized coordinate computation =====
    # Edges
    lon_verts = lon_range[0] + (lon_range[1] - lon_range[0]) * np.linspace(0, num_lon, num_lon + 1) / num_lon
    lat_verts = lat_range[0] + (lat_range[1] - lat_range[0]) * np.linspace(0, num_lat, num_lat + 1) / num_lat

    # Cell centers
    lon_centers = 0.5 * (lon_verts[:-1] + lon_verts[1:])
    lat_centers = 0.5 * (lat_verts[:-1] + lat_verts[1:])

    # Meshgrid for center coordinates
    lon_center_grid, lat_center_grid = np.meshgrid(lon_centers, lat_centers)

    # Write lat/lon
    var_lat[:, :] = lat_center_grid
    var_lon[:, :] = lon_center_grid

    if with_corners:
        # Meshgrid for edges
        lon_left, lat_bottom = np.meshgrid(lon_verts[:-1], lat_verts[:-1])
        lon_right, _ = np.meshgrid(lon_verts[1:], lat_verts[:-1])
        _, lat_top = np.meshgrid(lon_verts[:-1], lat_verts[1:])

        cla = np.zeros((4, num_lat, num_lon))
        clo = np.zeros((4, num_lat, num_lon))

        # Corners (vectorized)
        cla[0] = lat_bottom
        clo[0] = lon_left

        cla[1] = lat_bottom
        clo[1] = lon_right

        cla[2] = lat_top
        clo[2] = lon_right

        cla[3] = lat_top
        clo[3] = lon_left

        # Write corners
        var_cla[:, :, :] = cla
        var_clo[:, :, :] = clo

    nc.close()

    # ========== MASK FILE ==========
    nc = Dataset(mask_filename, "w", format="NETCDF4")

    nc.createDimension(f"x_{grid_name}", num_lon)
    nc.createDimension(f"y_{grid_name}", num_lat)

    frc_var_name = f"{grid_name}.frc"
    msk_var_name = f"{grid_name}.msk"
    adim = "adim"

    var_frc = nc.createVariable(frc_var_name, "f8",
                                (f"y_{grid_name}", f"x_{grid_name}"))
    var_frc.units = adim

    var_msk = nc.createVariable(msk_var_name, "i4",
                                (f"y_{grid_name}", f"x_{grid_name}"))
    var_msk.units = adim

    # Mask and fraction arrays (vectorized)
    frc = np.ones((num_lat, num_lon), dtype=np.float64)
    msk = np.zeros((num_lat, num_lon), dtype=np.int32)

    var_frc[:, :] = frc
    var_msk[:, :] = msk

    nc.close()
