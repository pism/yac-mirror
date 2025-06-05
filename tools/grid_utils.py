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


def plot_grid(ax, grid : ux.Grid, key, **kwargs):
    # exclude edges outside the extent
    # transform points to check the extent in the ax crs
    extent = ax.get_extent()
    extent_corners = np.array([(extent[0], extent[2]),
                               (extent[0], extent[3]),
                               (extent[1], extent[2]),
                               (extent[1], extent[3]),]).T
    center = np.array(((extent[0]+extent[1])/2, (extent[2]+extent[3])/2))
    extent_corners_lonlat = ccrs.PlateCarree().transform_points(ax.projection,
                                                                *extent_corners)
    center_lonlat = ccrs.PlateCarree().transform_points(ax.projection,
                                                        *center)[0]
    max_gcd = max([gcd(center_lonlat[0], center_lonlat[1], e[0], e[1])
                   for e in extent_corners_lonlat])

    grid_subset = grid.subset.bounding_circle(center_lonlat[:2], max_gcd)
    lc = grid_subset.to_linecollection(**kwargs)
    lc.set_label(grid.source_grid_spec)
    ax.add_collection(lc)

    # TODO: implement show index labels on key press


def get_grid(string):
    if m := re.match(r"^healpix(?P<zoom>\d+)(?P<order>[nr]?)", string):
        zoom = int(m.group("zoom"))
        nest = (m.group("order") == "n")
        return ux.Grid.from_healpix(zoom, pixels_only=False, nest=nest)

    return ux.open_grid(string)
