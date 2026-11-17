# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

"""The regular longitude-latitude grid of the radiation component.

Built at run time from its resolution rather than read from a file. Cells of
equal angular size, cyclic in longitude and reaching both poles, so that the
grid covers the sphere. Decomposed into bands of whole latitude rows, one band
per process, each holding its own rows and no halo.

Cells and vertices are numbered row by row from the south, longitude
running fastest, which is also the order of every array of values.
"""

import numpy as np


class Grid:
    """The rows of a global longitude-latitude grid one process holds.

    All coordinates are in radians.
    """

    def __init__(self, num_lon, num_lat, rank, size):
        if size > num_lat:
            raise ValueError(
                f"{num_lat} latitude rows cannot be shared by {size} "
                "processes")

        first_row = rank * num_lat // size
        last_row = (rank + 1) * num_lat // size

        lon_edges = np.linspace(0.0, 2.0 * np.pi, num_lon + 1)
        lat_edges = np.linspace(-0.5 * np.pi, 0.5 * np.pi, num_lat + 1)
        rows = np.arange(first_row, last_row)
        vertex_rows = np.arange(first_row, last_row + 1)
        columns = np.arange(num_lon)

        #: Longitudes of the cell edges; cyclic, so the last edge is omitted
        self.x_vertices = lon_edges[:-1]
        #: Latitudes of the edges of the rows held here
        self.y_vertices = lat_edges[first_row:last_row + 1]
        #: Longitudes of the cell centres
        self.x_cells = 0.5 * (lon_edges[:-1] + lon_edges[1:])
        #: Latitudes of the centres of the rows held here
        self.y_cells = 0.5 * (lat_edges[rows] + lat_edges[rows + 1])

        self.num_cells = num_lon * len(rows)
        self.global_cell_index = \
            (rows[:, np.newaxis] * num_lon + columns).ravel()
        self.global_vertex_index = \
            (vertex_rows[:, np.newaxis] * num_lon + columns).ravel()

        #: Longitude and latitude of every cell held here, in array order
        self.cell_lon, self.cell_lat = \
            (coordinates.ravel()
             for coordinates in np.meshgrid(self.x_cells, self.y_cells))
