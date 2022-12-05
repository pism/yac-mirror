#!/usr/bin/env python3

##
# @file netcdf2yac.py
# @brief reading a netcdf file and send its content via yac to the other component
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


from yac import *
import xarray as xr
import numpy as np

yac = YAC()
yac.def_datetime("2022-11-14T13:23:00", "2022-11-14T13:23:05")
yac.def_timestep_unit(TimeUnit.SECOND)
yac.def_calendar(Calendar.PROLEPTIC_GREGORIAN)

comp = yac.def_comp(f"C0")

f = xr.open_dataset("tsurf_unstruct.nc")

vertices_per_cell = f.dims["nv"]
nbr_cells = f.dims["cell"]

vtx = np.array([f["clon_bnds"].values.ravel(), f["clat_bnds"].values.ravel()])
vtx, cellidx = np.unique(vtx, return_inverse=True, axis=1)

grid = UnstructuredGrid("grid0", np.ones(nbr_cells)*vertices_per_cell,
                        vtx[0,:], vtx[1,:], cellidx)


points = grid.def_points(Location.CELL, f["clon"], f["clat"])

field = Field.create("example_field", comp, points, 1, "1")

yac.search()

time = f["time"]
for i, t in enumerate(time.values):
    print(t)
    field.put(f["tsurf"][i,:].values.reshape((-1, field.size)))
