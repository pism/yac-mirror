#
# @file Makefile.am
#
# @copyright Copyright  (C)  2020 Moritz Hanke <hanke@dkrz.de>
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

lib_LIBRARIES = libyac_core.a

include_HEADERS = \
        yac_mpi.h \
        yac_types.h \
        basic_grid_data.h \
        location.h \
        field_data.h \
        basic_grid.h \
        dist_grid.h \
        interp_grid.h \
        interp_method.h \
        interp_method_avg.h \
        interp_method_check.h \
        interp_method_conserv.h \
        interp_method_creep.h \
        interp_method_ncc.h \
        interp_method_nnn.h \
        interp_method_fixed.h \
        interp_method_file.h \
        interp_method_hcsbb.h \
        interp_method_spmap.h \
        interp_method_callback.h \
        interp_stack_config.h \
        interpolation.h \
        interp_weights.h \
        yac_core.h

if FCMODUC
mo_yac_core_mod = MO_YAC_CORE.$(FCMODEXT)
else
mo_yac_core_mod = mo_yac_core.$(FCMODEXT)
endif

nodist_include_HEADERS = $(mo_yac_core_mod)

libyac_core_a_SOURCES = \
        area.c \
        area.h \
        bnd_circle.c \
        bnd_triangle.c \
        check_overlap.c \
        clipping.c \
        clipping.h \
        ppm/core.c \
        ppm/core.h \
        ppm/ppm_xfuncs.h \
        ppm/symprefix.h \
        ppm/xmalloc.c \
        ppm/xstdio.c \
        dist_grid.c \
        dist_grid.h \
        dist_grid_internal.h \
        ensure_array_size.c \
        ensure_array_size.h \
        field_data.c \
        field_data.h \
        field_data_set.c \
        field_data_set.h \
        geometry.h \
        basic_grid_data.c \
        basic_grid_data.h \
        basic_grid.c \
        basic_grid.h \
        grid_cell.c \
        grid_cell.h \
        grid_curve2d.c \
        grid_reg2d.c \
        grid_reg2d_common.c \
        grid_reg2d_common.h \
        grid_unstruct.c \
        interp_grid.c \
        interp_grid.h \
        interp_grid_internal.h \
        interp_method.c \
        interp_method.h \
        interp_method_internal.h \
        interp_method_avg.c \
        interp_method_avg.h \
        interp_method_callback.c \
        interp_method_callback.h \
        interp_method_check.c \
        interp_method_check.h \
        interp_method_conserv.c \
        interp_method_conserv.h \
        interp_method_creep.c \
        interp_method_creep.h \
        interp_method_file.c \
        interp_method_file.h \
        interp_method_fixed.c \
        interp_method_fixed.h \
        interp_method_hcsbb.c \
        interp_method_hcsbb.h \
        interp_method_ncc.c \
        interp_method_ncc.h \
        interp_method_nnn.c \
        interp_method_nnn.h \
        interp_method_spmap.c \
        interp_method_spmap.h \
        interp_stack_config.c \
        interp_stack_config.h \
        interp_weights.c \
        interp_weights.h \
        interp_weights_internal.h \
        interpolation.c \
        interpolation.h \
        interpolation_exchange.c \
        interpolation_exchange.h \
        interpolation_utils.c \
        interpolation_utils.h \
        interpolation_direct.c \
        interpolation_direct.h \
        interpolation_direct_mf.c \
        interpolation_direct_mf.h \
        interpolation_fixed.c \
        interpolation_fixed.h \
        interpolation_sum_mvp_at_src.c \
        interpolation_sum_mvp_at_src.h \
        interpolation_sum_mvp_at_tgt.c \
        interpolation_sum_mvp_at_tgt.h \
        intersection.c \
        interval_tree.c \
        interval_tree.h \
        io_utils.c \
        io_utils.h \
        location.c \
        location.h \
        mergesort.c \
        mo_yac_core.F90 \
        proc_sphere_part.c \
        proc_sphere_part.h \
        quicksort.c \
        quicksort_template.h \
        quicksort_template_2.h \
        sphere_part.c \
        sphere_part.h \
        utils_core.c \
        utils_core.h \
        utils_common.h \
        yac_core.h \
        yac_lapack_interface.c \
        yac_lapack_interface.h \
        yac_mpi.c \
        yac_mpi.h \
        yac_mpi_common.h \
        yac_mpi_internal.h \
        yac_types.h \
        feenableexcept.h \
        interpolation_internal.h

AM_CFLAGS = \
        $(PIC_CFLAGS) \
        $(MPI_CFLAGS) \
        $(YAXT_CFLAGS) \
        $(NETCDF_CFLAGS) \
        $(LAPACK_CFLAGS)

$(mo_yac_core_mod): mo_yac_core.$(OBJEXT)
	@if test ! -f $@; then rm -f $<; $(MAKE) $<; fi

all-local: manifest.txt

manifest.txt: $(libyac_core_a_OBJECTS)
	$(AM_V_GEN):;{ \
	  for obj in $(libyac_core_a_OBJECTS); do \
	    echo "$(abs_builddir)/$$obj"; \
	  done; \
	} >$@

mostlyclean-local:
	-rm -f *.$(FCMODEXT) i.*.L *.i manifest.txt

# Compile *.F90 without CPPFLAGS, which are normally meant for the C compiler
# and might not be compatible with the Fortran compiler:
FCDEFS = $(FCPPDEF)HAVE_CONFIG_H
DEFAULT_FCINCLUDES = $(FCPPINC).@yac_fcisrc@ $(FCPPINC)..
PPFCCOMPILE = $(FC) $(FCDEFS) $(DEFAULT_FCINCLUDES) $(FCINCLUDES) \
	$(AM_FCFLAGS) $(FCFLAGS)
