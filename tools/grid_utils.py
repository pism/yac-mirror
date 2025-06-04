#!/usr/bin/env python3

# Copyright (c) 2024 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

import uxarray as ux
import re


def plot_grid(ax, grid : ux.Grid, key, **kwargs):
    lc = grid.to_linecollection(**kwargs)
    lc.set_label(grid.source_grid_spec)
    ax.add_collection(lc)
    # TODO: implement show index label son key press


def get_grid(string):
    print(string)
    if m := re.match(r"^healpix(?P<zoom>\d+)(?P<order>[nr]?)", string):
        zoom = int(m.group("zoom"))
        nest = (m.group("order") == "n")
        return ux.Grid.from_healpix(zoom, pixels_only=False, nest=nest)

    return ux.open_grid(string)
