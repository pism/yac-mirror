#
# @file Makefile.am
#
# @copyright Copyright  (C)  2023 Moritz Hanke <hanke@dkrz.de>
#                                 Rene Redler <rene.redler@mpimet.mpg.de>
#                                 Sergey Kosukhin <sergey.kosukhin@mpimet.mpg.de>
#                                 Teresa Holfeld <teresa.holfeld@zmaw.de>
#                                 Thomas Jahns <jahns@dkrz.de>
#
# @version 1.0
# @author Moritz Hanke <hanke@dkrz.de>
#         Rene Redler <rene.redler@mpimet.mpg.de>
#         Sergey Kosukhin <sergey.kosukhin@mpimet.mpg.de>
#         Thomas Jahns <jahns@dkrz.de>
#
# Keywords:
# Maintainer: Moritz Hanke <hanke@dkrz.de>
#             Rene Redler <rene.redler@mpimet.mpg.de>
#             Sergey Kosukhin <sergey.kosukhin@mpimet.mpg.de>
#             Thomas Jahns <jahns@dkrz.de>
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

lib_LIBRARIES = libyac_utils.a

include_HEADERS =               \
        yac_utils.h             \
        generate_cubed_sphere.h \
        generate_reg2d.h        \
        grid2vtk.h              \
        read_cube_csv_grid.h    \
        test_function.h         \
        vtk_output.h            \
        read_grid.h             \
        read_fesom_grid.h       \
        read_icon_grid.h        \
        read_mpiom_grid.h       \
        read_scrip_grid.h       \
        read_woa_data.h         \
        duplicate_stencils.h

if FCMODUC
mo_yac_utils_mod = MO_YAC_UTILS.$(FCMODEXT)
else
mo_yac_utils_mod = mo_yac_utils.$(FCMODEXT)
endif

nodist_include_HEADERS = $(mo_yac_utils_mod)

libyac_utils_a_SOURCES =        \
        duplicate_stencils.c    \
        duplicate_stencils.h    \
        generate_cubed_sphere.c \
        generate_cubed_sphere.h \
        generate_reg2d.c        \
        generate_reg2d.h        \
        grid2vtk.c              \
        grid2vtk.h              \
        mo_yac_utils.F90        \
        read_cube_csv_grid.c    \
        read_cube_csv_grid.h    \
        test_function.c         \
        test_function.h         \
        vtk_output.c            \
        vtk_output.h

if HAVE_NETCDF
libyac_utils_a_SOURCES +=       \
        read_grid.c             \
        read_grid.h             \
        read_fesom_grid.c       \
        read_fesom_grid.h       \
        read_icon_grid.c        \
        read_icon_grid.h        \
        read_mpiom_grid.c       \
        read_mpiom_grid.h       \
        read_scrip_grid.c       \
        read_scrip_grid.h       \
        read_woa_data.c         \
        read_woa_data.h
endif

AM_CFLAGS = \
        -I$(top_srcdir)/src \
        -I$(top_srcdir)/src/core \
        $(PIC_CFLAGS) \
        $(MPI_CFLAGS) \
        $(YAXT_CFLAGS) \
        $(NETCDF_CFLAGS)

$(mo_yac_utils_mod): mo_yac_utils.$(OBJEXT)
	@if test ! -f $@; then rm -f $<; $(MAKE) $<; fi

mostlyclean-local:
	-rm -f *.$(FCMODEXT) i.*.L *.i

# Compile *.F90 without CPPFLAGS, which are normally meant for the C compiler
# and might not be compatible with the Fortran compiler:
FCDEFS = $(FCPPDEF)HAVE_CONFIG_H
DEFAULT_FCINCLUDES = $(FCPPINC). $(FCPPINC)../src @yac_fcisrc@
PPFCCOMPILE = $(FC) $(FCDEFS) $(DEFAULT_FCINCLUDES) $(FCINCLUDES) \
	$(AM_FCFLAGS) $(FCFLAGS)
