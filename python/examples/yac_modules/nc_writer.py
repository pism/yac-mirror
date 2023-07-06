#!/usr/bin/env python3

##
# @file nc_writer.py
# @brief gets data from yac and write it to a netCDF file
#
# @copyright Copyright  (C)  2023 DKRZ, MPI-M
#
# @author Nils-Arne Dreier <dreier@dkrz.de>
#
#
# Keywords:
# Maintainer: Nils-Arne Dreier <dreier@dkrz.de>
# URL: https://dkrz-sw.gitlab-pages.dkrz.de/yac/
#
# This file is part of YAC.
#
# Redistribution and use in source and binary forms, with or without
# modification, are  permitted provided that the following conditions are
# met:
#
# Redistributions of source code must retain the above copyright notice,
# this list of conditions and the following disclaimer.
#
# Redistributions in binary form must reproduce the above copyright
# notice, this list of conditions and the following disclaimer in the
# documentation and/or other materials provided with the distribution.
#
# Neither the name of the DKRZ GmbH nor the names of its contributors
# may be used to endorse or promote products derived from this software
# without specific prior written permission.
#
# THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS
# IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
# TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A
# PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER
# OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
# EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
# PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
# PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
# LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
# NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
# SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
#

from yac import *
from netCDF4 import Dataset

import argparse
import isodate
import cftime
import numpy as np

def var(s):
    try:
        comp, grid, field = s.split(',')
        return comp, grid, field
    except:
        raise argparse.ArgumentTypeError(
            f"Variables must be specified by component_name,grid_name,field_name. Got: {s}"
        )

argparser = argparse.ArgumentParser(
    description="Get variables from YAC and write them to netCDF file",
    formatter_class=argparse.ArgumentDefaultsHelpFormatter)

argparser.add_argument("--compname", type=str, default="nc_writer",
                       help="YAC component name")

argparser.add_argument('--variables', nargs='+', type=var,
                       help='List of variables to plot', required=True)

argparser.add_argument('--filename', type=str, help="output filename", required=True)

argparser.add_argument('--grid', type=str, help="grid file", required=True)
argparser.add_argument('--pointtype', type=str, help="Kind of points to use",
                       choices=["vertex", "cell"], default="cell")

argparser.add_argument('--timestep', type=str, required=True,
                       help="output timestep (ISO_FORMAT)")

## todo interpolation (currently only NN supported)
## todo support collection size

args = argparser.parse_args()

yac = YAC.default_instance
comp = yac.predef_comp(args.compname)
grid_name = f"{args.compname}_grid"

dataset = Dataset(args.filename, "w")
time_counter = 0

def setup():
    global points

    start = isodate.parse_datetime(yac.start_datetime)
    end = isodate.parse_datetime(yac.end_datetime)
    dt = isodate.parse_duration(args.timestep)
    no_timesteps = int((end-start)/dt)+1
    time_dim = dataset.createDimension("time", no_timesteps)
    time_var = dataset.createVariable("time", "f8", ("time",))
    time_var.units = "seconds since "+yac.start_datetime
    time_range = [start+i*dt for i in range(no_timesteps)]
    time_var[:] = cftime.date2num(time_range, units=time_var.units)

    grid_dataset = Dataset(args.grid, "r")
    nv = grid_dataset.dimensions["nv"].size
    no_cells = grid_dataset.dimensions["cell"].size
    grid = UnstructuredGrid(grid_name, np.ones(no_cells)*nv,
                            grid_dataset["vlon"].__array__(), grid_dataset["vlat"].__array__(),
                            grid_dataset["vertex_of_cell"].__array__().T.flatten() - 1)
    if args.pointtype == "vertex":
        points = grid.def_points(Location.CORNER,
                                 grid_dataset["vlon"].__array__(),
                                 grid_dataset["vlat"].__array__())
    elif args.pointtype == "cell":
        points = grid.def_points(Location.CELL,
                                 grid_dataset["clon"].__array__(),
                                 grid_dataset["clat"].__array__())
    else:
        raise Exception("Unknown point type")

    point_dim = dataset.createDimension(args.pointtype, points.size)

def def_couples():
    global fields
    nnn = InterpolationStack()
    nnn.add_nnn(NNNReductionType.AVG, 1, 1.)

    fields = []
    for var in args.variables:
        if args.timestep is None:
            timestep = yac.get_field_timestep(*var)
        else:
            timestep = args.timestep
        collection_size = yac.get_field_collection_size(*var)
        fields.append(Field.create(var[2], comp, points, 1,
                                   timestep, TimeUnit.ISO_FORMAT))
        yac.def_couple(*var,
                       args.compname, grid_name, var[2],
                       timestep, TimeUnit.ISO_FORMAT, 0, nnn)

        dataset.createVariable(var[2], "f4", ("time", args.pointtype ))

def get_datetime():
    return np.min([isodate.parse_datetime(field.datetime)
                   for field in fields])

def step():
    global time_counter
    for field in fields:
        print(f"writing {field.name} at {field.datetime}")
        buf, info = field.get()
        dataset[field.name][time_counter,:] = buf
    time_counter += 1
