#!/usr/bin/env python3

### install pyximport to make this file runable without installing the yac module (needed for the tests)
import pyximport
pyximport.install(language_level=3)

from yac import *
import numpy as np
from mpi4py import MPI
import matplotlib.pyplot as plt

rank = MPI.COMM_WORLD.rank
version = version()
print(f"Moin from rank {rank}! I'm using YAC version {version}")

yac = YAC("coupling.xml", "coupling.xsd")

print(f"timespan: {yac.start_datetime} to {yac.end_datetime}")

comp = yac.def_comp(f"C{rank}")

x = np.linspace(-np.pi,np.pi,100)
y = np.linspace(-0.5*np.pi,0.5*np.pi,50)
grid = Reg2dGrid(f"grid{rank}", x, y)
print(f"The grid has {grid.nbr_corners} corners, {grid.nbr_edges} edges and {grid.nbr_cells} cells")

points = grid.def_points(Location.CORNER, x, y)
print(f"The points have size {points.size}")

grid.set_global_index(range(grid.nbr_corners), Location.CORNER)

field = Field.create("example_field", comp, points)

yac.search()

print(f"The role of field is {field.role}")
print(f"The timesteps are coupling: {field.coupling_timestep} - model: {field.model_timestep}")

if rank == 0:
    xv, yv = np.meshgrid(x, y, indexing="xy")
    buf = np.exp(-(xv**2+yv**2))
    print(f"Putting {field.name}...")
    field.put(buf.reshape((1,-1)))
else:
    print(f"Getting {field.name}...")
    buf, info = field.get()
    plt.imshow(buf.reshape((len(y),len(x))))
    plt.savefig("example.png")
