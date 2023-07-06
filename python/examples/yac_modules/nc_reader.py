#!/usr/bin/env python3

##
# @file nc_reader.py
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
import cftime
import isodate

argparser = argparse.ArgumentParser(
    description="Reads data from NetCDF file and puts them to YAC",
    formatter_class=argparse.ArgumentDefaultsHelpFormatter)

argparser.add_argument("--compname", type=str, default="nc_reader",
                       help="YAC component name")
argparser.add_argument('--filename', type=str, help="input filename", required=True)

argparser.add_argument('--grid', type=str,
                       help="grid file (instead of reading it from input file")


args = argparser.parse_args()

yac = YAC.default_instance
comp = yac.predef_comp(args.compname)
grid_name = f"{args.compname}_grid"

dataset = Dataset(args.filename, "r")
time_var = dataset["time"]
start = cftime.num2date(time_var[0], units=time_var.units, calendar="proleptic_gregorian")
end = cftime.num2date(time_var[-1], units=time_var.units, calendar="proleptic_gregorian")
timestep = cftime.num2date(time_var[1], units=time_var.units, calendar="proleptic_gregorian") - start

def_calendar(Calendar.PROLEPTIC_GREGORIAN)
yac.def_datetime(start.isoformat(), end.isoformat())

if args.grid is not None:
    grid_dataset = Dataset(args.grid, "r")
else:
    grid_dataset = dataset

def setup():
    global fields
    nv = grid_dataset.dimensions["nv"].size
    no_cells = grid_dataset.dimensions["cell"].size
    grid = UnstructuredGrid(grid_name, np.ones(no_cells)*nv,
                            grid_dataset["vlon"].__array__(), grid_dataset["vlat"].__array__(),
                            grid_dataset["vertex_of_cell"].__array__().T.flatten() - 1)
    corner_points = grid.def_points(Location.CORNER,
                                    grid_dataset["vlon"].__array__(),
                                    grid_dataset["vlat"].__array__())

    cell_points = grid.def_points(Location.CELL,
                                  grid_dataset["clon"].__array__(),
                                  grid_dataset["clat"].__array__())

    fields = []
    for name, v in dataset.variables.items():
        if len(v.dimensions) < 2:
            continue
        if "time" != v.dimensions[0]:
            continue
        if "cell" == v.dimensions[1]:
            points = cell_points
        elif "vertex" == v.dimensions[1]:
            points = corner_points
        else:
            continue
        # todo check for level o.Ä.
        fields.append(Field.create(name, comp, points, 1,
                                   str(timestep.seconds), TimeUnit.SECOND))

def def_couples():
    pass

def get_datetime():
    return np.min([isodate.parse_datetime(field.datetime)
                   for field in fields])

time_counter = 0
def step():
    global time_counter
    for field in fields:
        print(f"reading {field.name} at {field.datetime}")
        field.put(dataset[field.name][time_counter, :])
    time_counter += 1
