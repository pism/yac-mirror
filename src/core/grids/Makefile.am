# Copyright (c) 2025 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

noinst_LIBRARIES = libyac_core_grids.a

libyac_core_grids_a_SOURCES = \
    basic_grid.c \
    basic_grid.h \
    basic_grid_data.c \
    basic_grid_data.h \
    dist_grid.c \
    dist_grid.h \
    dist_grid_internal.h \
    grid_cell.c \
    grid_cell.h \
    grid_curve2d.c \
    grid_cloud.c \
    grid_reg2d.c \
    grid_reg2d_common.c \
    grid_reg2d_common.h \
    grid_reg2d_rot.c \
    grid_unstruct.c

AM_CPPFLAGS = \
    -I$(top_builddir)/src \
    -I$(top_srcdir)/src/core \
    -I$(top_srcdir)/src/core/grids

AM_CFLAGS = \
    $(PIC_CFLAGS) \
    $(OPENMP_CFLAGS) \
    $(MPI_CFLAGS) \
    $(YAXT_CFLAGS) \
    $(NETCDF_CFLAGS) \
    $(LAPACK_CFLAGS)

all_local = manifest.txt

manifest.txt: $(libyac_core_grids_a_OBJECTS)
	$(AM_V_GEN):;{ \
	  for obj in $(libyac_core_grids_a_OBJECTS); do \
	    echo "$(abs_builddir)/$$obj"; \
	  done; \
	} >$@

MOSTLYCLEANFILES = manifest.txt

all-local: $(all_local)