#!/usr/bin/env python3

### install pyximport to make this file runable without installing the yac module (needed for the tests)
import pyximport
pyximport.install(language_level=3)

from yac import *
import xarray as xr
import numpy as np

yac = YAC("coupling.xml", "coupling.xsd")
comp = yac.def_comp(f"C0")

f = xr.open_dataset("tsurf.nc")
deg2rad = np.pi/180
lon = deg2rad*f["lon"]
lat = deg2rad*f["lat"]

grid = Reg2dGrid(f"grid0", lon, lat)
points = grid.def_points(Location.CORNER, lon, lat)

field = Field.create("example_field", comp, points)

yac.search()
time = f["time"]
for i, t in enumerate(time.values):
    print(t)
    field.put(f["tsurf"][i, :, :].values.reshape((1,-1)))
