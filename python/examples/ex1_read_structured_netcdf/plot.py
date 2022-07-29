#!/usr/bin/env python3

from yac import *
import numpy as np
from mpi4py import MPI
try:
    import matplotlib.pyplot as plt
except:
    pass

rank = MPI.COMM_WORLD.rank
print(f"Moin from rank {rank}! I'm using YAC version {version()}")

yac = YAC("coupling.xml", "coupling.xsd")

comp = yac.def_comp(f"C1")

x = np.linspace(0,2*np.pi,100)
y = np.linspace(-0.5*np.pi,0.5*np.pi,50)
grid = Reg2dGrid(f"grid1", x, y)
points = grid.def_points(Location.CORNER, x, y)

field = Field.create("example_field", comp, points)

yac.search()

buf = np.zeros((1,points.size))
time = yac.start_datetime
while True:
    buf, info = field.get(buf)
    try:
        plt.imshow(buf.reshape((len(y),len(x)))[::-1,::-1])
        plt.savefig(f"plot_{time}.png")
    except:
        pass
    time += field.model_timestep
    if info > 2:
        break
