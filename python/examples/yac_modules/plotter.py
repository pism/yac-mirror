#!/usr/bin/env python3

##
# @file plotter.py
# @brief defining a model component that plots fields from other components
#
# @copyright Copyright  (C)  2022 DKRZ, MPI-M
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


import os
from yac import *
import numpy as np
import matplotlib.pyplot as plt
import argparse
import pathlib
import datetime

def var(s):
    try:
        comp, grid, field = s.split(',')
        return comp, grid, field
    except:
        raise argparse.ArgumentTypeError(
            f"Variables must be specified by component_name,grid_name,field_name. Got: {s}"
        )

argparser = argparse.ArgumentParser(
    description="Plot variables in an YAC environment on a regular grid",
    formatter_class=argparse.ArgumentDefaultsHelpFormatter)
argparser.add_argument('--variables', nargs='+', type=var,
                            help='List of variables to plot', required=True)

argparser.add_argument("--resolution", type=int, nargs=2, default=[100,50],
                       help="Resolution (lon,lat)")

argparser.add_argument("--bounds", type=float, nargs=4, default=[0,2*np.pi,-0.5*np.pi, 0.5*np.pi],
                       help="extent to plot")

argparser.add_argument("--outdir", type=pathlib.Path, default=".",
                       help="output path for generated images")

args = argparser.parse_args()

yac = YAC.default_instance
comp = yac.predef_comp("plotter")

def setup():
    global x, y, points
    x = np.linspace(args.bounds[0],args.bounds[1],args.resolution[0])
    y = np.linspace(args.bounds[2],args.bounds[3],args.resolution[1])
    grid = Reg2dGrid(f"plot_grid", x, y)
    points = grid.def_points(Location.CORNER, x, y)

def def_couples():
    global fields
    nnn = InterpolationStack()
    nnn.add_nnn(NNNReductionType.AVG, 1, 1.)

    fields = []
    for var in args.variables:
        timestep = yac.get_field_timestep(*var)
        collection_size = yac.get_field_collection_size(*var)
        fields.append(Field.create(var[2], comp, points, 1,
                                   timestep, TimeUnit.ISO_FORMAT))
        yac.def_couple(*var,
                       "plotter", "plot_grid", var[2],
                       timestep, TimeUnit.ISO_FORMAT, 0, nnn)

    for field in fields:
        for i in range(field.collection_size):
            os.makedirs(args.outdir / f"{field.name}_{i}", exist_ok=True)

def get_datetime():
    return np.min([datetime.datetime.fromisoformat(field.datetime)
                   for field in fields])

def step():
    for field in fields:
        time = field.datetime
        print(f"plotting {field.name} at {time}")
        buf, info = field.get()
        for i in range(buf.shape[0]):
            plt.imshow(buf[i,:].reshape((len(y),len(x)))[::-1,:],
                       extent=args.bounds)
            plt.title(f"{field.name} - {field.datetime}")
            plt.colorbar()
            plt.savefig(args.outdir / f"{field.name}_{i}/{time}.png")
            plt.clf()
