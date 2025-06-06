#!/usr/bin/env python3

# Copyright (c) 2024 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

import uxarray as ux
import re
from cartopy import crs as ccrs
import matplotlib.patheffects as PathEffects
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
    emask = np.any(vmask[grid.edge_node_connectivity], axis=-1)
    cmask = np.any(vmask[grid.face_node_connectivity], axis=-1)
    edge_node_local = grid.edge_node_connectivity.values[emask, :].T

    ax.plot(grid.node_lon.values[edge_node_local],
            grid.node_lat.values[edge_node_local],
            transform=ccrs.Geodetic(),
            label=grid.source_grid_spec,
            **plot_kwargs)

    text_kwargs = {}
    if "color" in plot_kwargs:
        text_kwargs["color"] = plot_kwargs["color"]

    def add_label_in_extent(x, y, txt):
        return [ax.text(xx, yy, tt, ha="center", va="center", transform=ccrs.PlateCarree(),
                        path_effects=[PathEffects.withStroke(linewidth=1, foreground='black')],
                        zorder=999, visible=False,
                        **text_kwargs)
                for xx, yy, tt in zip(x, y, txt)]

    cell_labels = add_label_in_extent(
        grid.face_lon[cmask], grid.face_lat[cmask], cmask.nonzero()[0])

    def show_cell_labels(visibility):
        for label in cell_labels:
            label.set_visible(visibility)

    edge_labels = add_label_in_extent(
        grid.edge_lon[emask], grid.edge_lat[emask], emask.nonzero()[0])

    def show_edge_labels(visibility):
        for label in edge_labels:
            label.set_visible(visibility)

    vert_labels = add_label_in_extent(
        grid.node_lon[vmask], grid.node_lat[vmask], vmask.nonzero()[0])

    def show_vert_labels(visibility):
        for label in vert_labels:
            label.set_visible(visibility)

    label_state = 0

    def handle_key_press_event(event):
        nonlocal label_state
        if event.key == key:
            label_state = (label_state + 1) % 4
            show_cell_labels(label_state == 1)
            show_edge_labels(label_state == 2)
            show_vert_labels(label_state == 3)
            ax.figure.canvas.draw_idle()

    if key:
        ax.figure.canvas.mpl_connect('key_press_event', handle_key_press_event)


def get_grid(string):
    if m := re.match(r"^healpix(?P<zoom>\d+)(?P<order>[nr]?)", string):
        zoom = int(m.group("zoom"))
        nest = (m.group("order") == "n")
        return ux.Grid.from_healpix(zoom, pixels_only=False, nest=nest)

    return ux.open_grid(string)
