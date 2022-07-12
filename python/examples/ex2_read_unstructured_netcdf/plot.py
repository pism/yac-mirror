#!/usr/bin/env python3

### install pyximport to make this file runable without installing the yac module (needed for the tests)
import pyximport
pyximport.install(language_level=3)

from yac import *
import numpy as np
from mpi4py import MPI
import matplotlib.pyplot as plt

rank = MPI.COMM_WORLD.rank
print(f"Moin from rank {rank}! I'm using YAC version {version()}")

yac = YAC("coupling.xml", "coupling.xsd")

comp = yac.def_comp(f"C1")

rad2deg = 2*np.pi/180
HH = (rad2deg*53.56684, rad2deg*9.9765)

grid = UnstructuredGrid(f"grid1", 1, *HH, [0])
points = grid.def_points(Location.CORNER, *HH)

field = Field.create("example_field", comp, points)

yac.search()

time = yac.start_datetime
data = []
x = []
while True:
    d, info = field.get()
    data.append(d[0])
    time += field.model_timestep
    x.append(time)
    if info > 2:
        break
plt.plot(x,data)
plt.savefig("tsurf_HH.png")
