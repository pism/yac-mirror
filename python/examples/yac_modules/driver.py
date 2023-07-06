#!/usr/bin/env python3

##
# @file driver.py
# @brief a driver code combining different compoents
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

import sys
import argparse
import datetime
import numpy as np
from mpi4py import MPI # calls MPI_Abort if an excpetion is raised

from yac import *

argparser = argparse.ArgumentParser(prefix_chars='+',
                                    fromfile_prefix_chars='@',
                                    description="Driver example using YAC python bindings")
argparser.add_argument("+component", type=str, nargs='*',
                       help="List of components to run", action='append',
                       required = True)
argparser.add_argument("+start", type=str,
                       help="The startdate of the simulation")
argparser.add_argument("+end", type=str,
                       help="The enddate of the simulation")
argparser.add_argument("+timestep", type=int,
                       help="Timestep for the model (and all components) in seconds")
args, unknown = argparser.parse_known_args()

## Initialization
def_calendar(Calendar.PROLEPTIC_GREGORIAN)
yac = YAC(default_instance=True)
yac.def_datetime(args.start, args.end)

## components call predef_comp in their __init__ method
components = []
for comp in args.component:
    sys.argv = comp
    components.append(__import__(comp[0]))

# finish component definition by adding a own component
yac.def_comps()
print("Components: ", yac.component_names)

# let the components setup their grids, fields etc.
for comp in components:
    comp.setup()

yac.sync_def()

# some components might add something after synchronization
for comp in components:
    comp.def_couples()

yac.enddef()

end_datetime = datetime.datetime.fromisoformat(yac.end_datetime)

while any(c.get_datetime() <= end_datetime for c in components):
    min_comp = min(components, key=lambda c: c.get_datetime())
    min_comp.step()
