from mpi4py import MPI
from yac.core import (BasicGrid,
                      DistGridPair,
                      InterpField,
                      InterpGrid,
                      InterpolationStack,
                      compute_weights,
                      YAC_LOC_CELL,
                      YAC_LOC_CORNER,
                      )
import numpy as np
import sys

grid_dir = sys.argv[1]

reg_grid = BasicGrid.reg_2d_new("reg_grid",
                                np.linspace(-2, 2, 20),
                                np.linspace(-1.5, 1.5, 20))
src_field = InterpField(reg_grid, YAC_LOC_CORNER)
reg_grid.to_file("g2.nc")

icon_grid, icon_cells = BasicGrid.read_icon(grid_dir+"icon_grid_0030_R02B03_G.nc",
                                            "icon")

interp_stack = InterpolationStack()
interp_stack.add_nnn(n=3)

weights = compute_weights(interp_stack,
                          src_field,
                          icon_cells)

weights.write_to_file("weights.nc")

interpolate = weights.get_interpolation()

src = np.ones((20, 20), dtype=np.float64).reshape(400)

tgt = interpolate(src=src)
assert np.all(tgt == 1.0), "Wrong result"
