#
# @file Makefile.am
#
# @copyright Copyright  (C)  2013 Moritz Hanke <hanke@dkrz.de>
#                                 Rene Redler <rene.redler@mpimet.mpg.de>
#                                 Teresa Holfeld <teresa.holfeld@zmaw.de>
#                                 Thomas Jahns <jahns@dkrz.de>
#
# @version 1.0
# @author Moritz Hanke <hanke@dkrz.de>
#         Rene Redler <rene.redler@mpimet.mpg.de>
#         Teresa Holfeld <teresa.holfeld@zmaw.de>
#         Thomas Jahns <jahns@dkrz.de>
#
# Keywords:
# Maintainer: Moritz Hanke <hanke@dkrz.de>
#             Rene Redler <rene.redler@mpimet.mpg.de>
#             Teresa Holfeld <teresa.holfeld@zmaw.de>
#             Thomas Jahns <jahns@dkrz.de>
# URL: https://doc.redmine.dkrz.de/YAC/html/index.html
#
# This file is part of YAC.
#
# YAC is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, either version 3 of the License, or
# (at your option) any later version.
#
# YAC is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with YAC.  If not, see <http://www.gnu.org/licenses/gpl.txt>.
#

lib_LIBRARIES = libyac.a

include_HEADERS = yac_interface.h
nodist_include_HEADERS = yac_config.h

if FORTRAN_MOD_UC
mo_yac_finterface_mod = MO_YAC_FINTERFACE.$(FCMODEXT)
else
mo_yac_finterface_mod = mo_yac_finterface.$(FCMODEXT)
endif

nodist_include_HEADERS += $(mo_yac_finterface_mod)

pkgconfigdir = $(libdir)/pkgconfig
dist_noinst_DATA = pkgconfig/yac.pc.in
nodist_pkgconfig_DATA = pkgconfig/yac.pc

libyac_a_SOURCES =                              \
        area.c                                  \
        area.h                                  \
        bisection_search.c                      \
        bnd_circle.c                            \
        bnd_triangle.c                          \
        bucket_search.c                         \
        bucket_search.h                         \
        cfortran.h                              \
        check_overlap.c                         \
        clipping.c                              \
        clipping.h                              \
        communicator.c                          \
        communicator.h                          \
        communicator_local.c                    \
        communicator_local.h                    \
        communicator_mpi.c                      \
        communicator_mpi.h                      \
        component.c                             \
        component.h                             \
        couple_config.c                         \
        couple_config.h                         \
        dep_list.c                              \
        dep_list.h                              \
        domain.c                                \
        domain.h                                \
        ensure_array_size.c                     \
        ensure_array_size.h                     \
        event.c                                 \
        event.h                                 \
        field_interpolation_gen.c               \
        field_interpolation_gen.h               \
        field_interpolation_gen_src.c           \
        field_interpolation_gen_src.h           \
        field_interpolation_gen_src_tgt.c       \
        field_interpolation_gen_src_tgt.h       \
        field_interpolation_gen_tgt.c           \
        field_interpolation_gen_tgt.h           \
        fields.c                                \
        fields.h                                \
        find_overlapping_cells.c                \
        geometry.h                              \
        global_search.c                         \
        global_search.h                         \
        grid.c                                  \
        grid.h                                  \
        grid_cell.c                             \
        grid_cell.h                             \
        grid_curve2d.c                          \
        grid_curve2d.h                          \
        grid_reg2d.c                            \
        grid_reg2d.h                            \
        grid_reg2d_common.c                     \
        grid_reg2d_common.h                     \
        grid_search.c                           \
        grid_search.h                           \
        grid_search_utils.c                     \
        grid_search_utils.h                     \
        grid_unpack.c                           \
        grid_unstruct.c                         \
        grid_unstruct.h                         \
        interpolation_method.c                  \
        interpolation_method.h                  \
        interpolation_method_avg.c              \
        interpolation_method_avg.h              \
        interpolation_method_check.c            \
        interpolation_method_check.h            \
        interpolation_method_conserv.c          \
        interpolation_method_conserv.h          \
        interpolation_method_file.c             \
        interpolation_method_file.h             \
        interpolation_method_fixed.c            \
        interpolation_method_fixed.h            \
        interpolation_method_hcsbb.c            \
        interpolation_method_hcsbb.h            \
        interpolation_method_nnn.c              \
        interpolation_method_nnn.h              \
        interpolation_method_patch.c            \
        interpolation_method_patch.h            \
        interpolation_method_patch_smooth.c     \
        interpolation_method_patch_smooth.h     \
        interpolation_method_spmap.c            \
        interpolation_method_spmap.h            \
        interpolation_plan.c                    \
        interpolation_plan.h                    \
        intersection.c                          \
        interval_tree.c                         \
        interval_tree.h                         \
        mask.c                                  \
        mask.h                                  \
        mergesort.c                             \
        mo_yac_finterface.f90                   \
        nnn_search.c                            \
        nnn_search.h                            \
        patch_recovery.c                        \
        patch_recovery.h                        \
        points.c                                \
        points.h                                \
        quicksort.c                             \
        quicksort_template.h                    \
        search.h                                \
        sphere_part.c                           \
        sphere_part.h                           \
        utils.c                                 \
        utils.h                                 \
        version.h                               \
        xml/config_xml.c                        \
        xml/config_xml.h                        \
        xml/interpolation_enum.c                \
        xml/interpolation_enum.h                \
        yac_finalize.c                          \
        yac_finterface.f90                      \
        yac_init.c                              \
        yac_interface.c                         \
        yac_interface.h                         \
        yac_lapack_interface.h                  \
        yac_redirstdout.c                       \
        yacpar.h                                \
        core/core.c                             \
        core/core.h                             \
        core/ppm_xfuncs.h                       \
        core/symprefix.h                        \
        core/xmalloc.c                          \
        core/xstdio.c

AM_CPPFLAGS = $(LAPACK_INCLUDE) $(MTIME_C_INCLUDE) $(XML2_C_INCLUDE) $(NETCDF_C_INCLUDE) $(MPI_C_INCLUDE)

yac_finterface.$(OBJEXT): $(mo_yac_finterface_mod)
$(mo_yac_finterface_mod): mo_yac_finterface.$(OBJEXT)
	@if test ! -f $@; then rm -f $<; $(MAKE) $<; fi
MOSTLYCLEANFILES = $(mo_yac_finterface_mod)

clean-local:
	-rm -f i.*.L *.i
