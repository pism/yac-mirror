#!/usr/bin/env python3

##
# @file yac.pyx
# @brief Register one point as a field and plotting the time series for that field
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
import numpy as np
try:
    import matplotlib.pyplot as plt
except:
    pass

print(f"Moin! I'm using YAC version {version()}")

yac = YAC()
def_calendar(Calendar.PROLEPTIC_GREGORIAN)

comp = yac.def_comp(f"C1")

rad2deg = 2*np.pi/180
HH = (rad2deg*53.56684, rad2deg*9.9765)

grid = UnstructuredGrid(f"grid1", 1, *HH, [0])
points = grid.def_points(Location.CORNER, *HH)

field = Field.create("example_field", comp, points, 1, "1", TimeUnit.SECOND)

yac.enddef()

nnn = InterpolationStack()
nnn.add_nnn(NNNReductionType.AVG, 1, 1.)

yac.def_couple("C0", "grid0", "example_field",
               "C1", "grid1", "example_field",
               "1", TimeUnit.SECOND, 0, nnn)


yac.search()

time = yac.start_datetime
data = []
x = []
while True:
    d, info = field.get()
    data.append(d[0])
    time += field.timestep
    x.append(time)
    if info == Action.GET_FOR_RESTART or info == Action.OUT_OF_BOUND:
        break
try:
    plt.plot(x,data)
    plt.savefig("tsurf_HH.png")
except:
    pass
