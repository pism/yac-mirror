#!/usr/bin/env python3

from yac import *
import xarray as xr
import numpy as np

yac = YAC("coupling.xml", "coupling.xsd")
comp = yac.def_comp(f"C0")

f = xr.open_dataset("icon_grid_0030_R02B03_G.nc")

vertices_per_cell = f.dims["nv"]
nbr_cells = f.dims["cell"]
print(max(f["vertex_of_cell"].values.ravel()))
cell_to_vertices = f["vertex_of_cell"].values.T.ravel() -1 # convert to zero based indices
grid = UnstructuredGrid("grid0", np.ones(nbr_cells)*vertices_per_cell,
                        f["vlon"], f["vlat"], cell_to_vertices)


points = grid.def_points(Location.CELL, f["clon"], f["clat"])

field = Field.create("example_field", comp, points)

yac.search()

field.put(f["cell_sea_land_mask"].values.reshape((-1, field.size)))
