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
nodist_include_HEADERS += MO_YAC_FINTERFACE.$(FCMODEXT)
else
nodist_include_HEADERS += mo_yac_finterface.$(FCMODEXT)
endif

libyac_a_SOURCES =                              \
        area.h                                  \
        area.c                                  \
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
        fields.c                                \
        fields.h                                \
        field_interpolation_gen.c               \
        field_interpolation_gen.h               \
        field_interpolation_gen_src.c           \
        field_interpolation_gen_src.h           \
        field_interpolation_gen_src_tgt.c       \
        field_interpolation_gen_src_tgt.h       \
        field_interpolation_gen_tgt.c           \
        field_interpolation_gen_tgt.h           \
        find_overlapping_cells.c                \
        geometry.h                              \
        geometry_tools.c                        \
        global_search.c                         \
        global_search.h                         \
        grid.c                                  \
        grid.h                                  \
        grid_cell.c                             \
        grid_cell.h                             \
        grid_search.c                           \
        grid_search.h                           \
        grid_search_utils.c                     \
        grid_search_utils.h                     \
        grid_curve2d.c                          \
        grid_curve2d.h                          \
        grid_reg2d.c                            \
        grid_reg2d.h                            \
        grid_reg2d_common.c                     \
        grid_reg2d_common.h                     \
        grid_unpack.c                           \
        grid_unstruct.c                         \
        grid_unstruct.h                         \
        yac_interface.c                         \
        yac_interface.h                         \
        interpolation_method.c                  \
        interpolation_method.h                  \
        interpolation_method_avg.c              \
        interpolation_method_avg.h              \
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
        interpolation_method_check.c            \
        interpolation_method_check.h            \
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
        search.h                                \
        sphere_part.c                           \
        sphere_part.h                           \
        utils.c                                 \
        utils.h                                 \
        yac_init.c                              \
        yac_finterface.f90                      \
        yac_finalize.c                          \
        yac_redirstdout.c                       \
        yacpar.h                                \
        xml/config_xml.c                        \
        xml/config_xml.h                        \
        xml/interpolation_enum.c                \
        xml/interpolation_enum.h

AM_FCFLAGS = -I$(srcdir)/../src/xml

AM_CPPFLAGS = -I$(srcdir)/../src/xml $(MTIME_C_INCLUDE) \
	$(XML2_C_INCLUDE) $(NETCDF_C_INCLUDE) $(LAPACK_INCLUDE)

if MPI_ENABLED
AM_FCFLAGS += $(FPP_DEFOPT)YAC_MPI_ENABLED $(MPI_FC_INCLUDE)
AM_CPPFLAGS += -DYAC_MPI_ENABLED  $(MPI_C_INCLUDE)
endif

yac_finterface.$(OBJEXT): mo_yac_finterface.$(OBJEXT)

if FORTRAN_MOD_UC
MO_YAC_FINTERFACE.$(FCMODEXT): mo_yac_finterface.$(OBJEXT)
else
mo_yac_finterface.$(FCMODEXT): mo_yac_finterface.$(OBJEXT)
endif
	@if test ! -f $@; then rm -f $<; $(MAKE) $<; fi

EXTRA_DIST = \
	xml/interpolation.xml

clean-local:
	-rm -f *.$(FCMODEXT) i.*.L
