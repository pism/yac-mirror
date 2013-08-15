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
# URL: https://redmine.dkrz.de/doc/YAC/html/index.html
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

libyac_a_SOURCES = 							\
	area.h                                                          \
	area.c                                                          \
	bisection_search.c						\
	bnd_circle.c							\
	bucket_search.c							\
	check_overlap.c							\
	clipping.c                                                      \
	clipping.h                                                      \
	communicator.c							\
	communicator.h							\
	communicator_local.c						\
	communicator_local.h						\
	communicator_mpi.c						\
	communicator_mpi.h						\
	component.c							\
	component.h							\
	couple_config.c							\
	couple_config.h							\
	data_exchange.c							\
	data_exchange.h							\
	dep_list.c							\
	dep_list.h							\
	direct_data_exchange.c						\
	direct_data_exchange.h						\
	direct_data_exchange_coll.c					\
	direct_data_exchange_coll.h					\
	domain.c							\
	domain.h							\
	ensure_array_size.c						\
	ensure_array_size.h						\
	event.c								\
	event.h								\
	fields.c							\
	fields.h							\
	field_interpolation.c						\
	field_interpolation.h						\
	field_interpolation_src.c					\
	field_interpolation_src.h					\
	field_interpolation_src_tgt.c					\
	field_interpolation_src_tgt.h					\
	field_interpolation_tgt.c					\
	field_interpolation_tgt.h					\
	find_overlapping_cells.c					\
	finterface.F90							\
	finterface_description.F90					\
	global_search.c							\
	global_search.h							\
	grid.c								\
	grid.h								\
	grid_search.c							\
	grid_search.h							\
	grid_curve2d.c							\
	grid_curve2d.h							\
	grid_reg2d.c							\
	grid_reg2d.h							\
	grid_unpack.c							\
	grid_unstruct.c							\
	grid_unstruct.h							\
	halo_data_exchange.c						\
	halo_data_exchange.h						\
	interface.c							\
	interface.h							\
	interpolation_method.c						\
	interpolation_method.h						\
	interpolation_method_avg.c					\
	interpolation_method_avg.h					\
	interpolation_method_conserv.c					\
	interpolation_method_conserv.h					\
	interpolation_method_fixed.c					\
	interpolation_method_fixed.h					\
	interpolation_method_nnn.c					\
	interpolation_method_nnn.h					\
	interpolation_plan.c						\
	interpolation_plan.h						\
	mask.c								\
	mask.h								\
	patch_recovery.c                                                \
	patch_recovery.h                                                \
	points.c							\
	points.h							\
	quicksort.c							\
	utils.c		 						\
	utils.h								\
	yac_init.c							\
	yac_finalize.c							\
	yac_send.c                                                      \
	xml/config_xml.c                                                \
	xml/config_xml.h						\
	xml/interpolation_enum.c                                        \
	xml/interpolation_enum.h                                        \
        mtime/include/libmtime.h                                        \
        mtime/include/mtime_calendar360day.h                            \
        mtime/include/mtime_calendar365day.h                            \
        mtime/include/mtime_calendarGregorian.h                         \
        mtime/include/mtime_calendar.h                                  \
        mtime/include/mtime_date.h                                      \
        mtime/include/mtime_datetime.h                                  \
        mtime/include/mtime_eventHandling.h                             \
        mtime/include/mtime_eventList.h                                 \
        mtime/include/mtime_iso8601.h                                   \
        mtime/include/mtime_julianDay.h                                 \
        mtime/include/mtime_timedelta.h                                 \
        mtime/include/mtime_time.h                                      \
        mtime/include/orbit.h                                           \
        mtime/src/kepler.c                                              \
        mtime/src/mtime_calendar360day.c                                \
        mtime/src/mtime_calendar365day.c                                \
        mtime/src/mtime_calendar.c                                      \
        mtime/src/mtime_calendarGregorian.c                             \
        mtime/src/mtime_date.c                                          \
        mtime/src/mtime_datetime.c                                      \
        mtime/src/mtime_eventHandling.c                                 \
        mtime/src/mtime_eventList.c                                     \
        mtime/src/mtime_iso8601.c                                       \
        mtime/src/mtime_julianDay.c                                     \
        mtime/src/mtime_time.c                                          \
        mtime/src/mtime_timedelta.c                                     \
        mtime/src/orbit.c                                               \
        mtime/src/vsop87.c

AM_FCFLAGS = -I$(srcdir)/../src/xml

AM_CFLAGS = -I$(srcdir)/../src/xml -I$(srcdir)/../src/mtime/include $(XML2_C_INCLUDE)

if ! use_iso_c_fortran
AM_FCFLAGS += $(FPP_DEFOPT)__WITHOUT_ISO_C_BINDING
endif

if USE_MPI
AM_FCFLAGS += $(FPP_DEFOPT)USE_MPI $(MPI_FC_INCLUDE)
AM_CFLAGS += -DUSE_MPI  $(MPI_C_INCLUDE)
endif

finterface.$(OBJEXT): finterface_description.$(OBJEXT)
