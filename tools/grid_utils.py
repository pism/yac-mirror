#!/usr/bin/env python3

# Copyright (c) 2024 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

import uxarray as ux
import re
from cartopy import crs as ccrs
import numpy as np


# Great Circle Distance
def gcd(a_lon, a_lat, b_lon, b_lat):
    a_lon, a_lat, b_lon, b_lat = np.deg2rad((a_lon, a_lat, b_lon, b_lat))
    a = np.sin((b_lat - a_lat)/2)**2 + np.cos(a_lat)*np.cos(b_lat)*np.sin((a_lon - b_lon)/2)**2
    c = 2*np.asin(np.sqrt(a))
    return np.rad2deg(c)


def plot_grid(ax, grid : ux.Grid, key, **plot_kwargs):
    # exclude edges outside the extent
    # transform points to check the extent in the ax crs

    # exclude edges outside the extent
    # transform points to check the extent in the ax crs
    vx, vy, vz = ax.projection.transform_points(
        ccrs.PlateCarree(), grid.node_lon, grid.node_lat).T

    extent = ax.get_extent()
    vmask = (vx >= extent[0]) * (vx <= extent[1]) * \
        (vy >= extent[2]) * (vy <= extent[3])
    emask = vmask[grid.edge_node_connectivity[:, 0]] + vmask[grid.edge_node_connectivity[:, 1]]
    edge_node_local = grid.edge_node_connectivity.values[emask, :].T

    ax.plot(grid.node_lon.values[edge_node_local],
            grid.node_lat.values[edge_node_local],
            transform=ccrs.Geodetic(),
            **plot_kwargs)

    # TODO: implement show index labels on key press


def get_grid(string):
    if m := re.match(r"^healpix(?P<zoom>\d+)(?P<order>[nr]?)", string):
        zoom = int(m.group("zoom"))
        nest = (m.group("order") == "n")
        return ux.Grid.from_healpix(zoom, pixels_only=False, nest=nest)

    return ux.open_grid(string)
