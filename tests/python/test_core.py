from mpi4py import MPI
from yac.core import (BasicGrid,
                      DistGridPair,
                      InterpField,
                      InterpGrid,
                      InterpStackConfig,
                      InterpStack,
                      do_search,
                      YAC_LOC_CORNER,
                      )
import numpy as np

g1 = BasicGrid.reg_2d_new("g1",
                          np.linspace(-3, 3, 10),
                          np.linspace(-1, 1, 10))

g1.to_file("g1.nc")

g2 = BasicGrid.reg_2d_new("g2",
                          np.linspace(-2, 2, 20),
                          np.linspace(-1.5, 1.5, 20))
g2.to_file("g2.nc")

dgp = DistGridPair(g1, g2)

src_field = InterpField(YAC_LOC_CORNER, -1)
tgt_field = InterpField(YAC_LOC_CORNER, -1)

ig = InterpGrid(dgp, "g1", "g2", src_field, tgt_field)

isc = InterpStackConfig()
isc.add_nnn(n=3)

s = InterpStack(isc)

weights = do_search(s, ig)

weights.write_to_file("weights.nc", "g1", "g2", 81, 361)

interp = weights.get_interpolation()

src = np.random.rand(10, 10)

tgt = interp(src=src)
print(tgt)
