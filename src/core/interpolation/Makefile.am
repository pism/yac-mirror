# Copyright (c) 2024 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

SUBDIRS = methods operators

noinst_LIBRARIES = libyac_core_interpolation.a

libyac_core_interpolation_a_SOURCES = \
    interp_grid.c \
    interp_grid.h \
    interp_grid_internal.h \
    interp_stack_config.c \
    interp_stack_config.h \
    interp_weights.c \
    interp_weights.h \
    interp_weights_internal.h \
    interpolation.c \
    interpolation.h \
    interpolation_exchange.c \
    interpolation_exchange.h \
    interpolation_gen_config.c \
    interpolation_gen_config.h \
    interpolation_gen_config_internal.h \
    interpolation_internal.h \
    interpolation_utils.c \
    interpolation_utils.h

# Link with libraries from subdirectories
libyac_core_interpolation_a_LIBADD = \
    methods/libyac_core_interp_methods.a \
    operators/libyac_core_interp_operators.a

AM_CPPFLAGS = \
    -I$(top_builddir)/src \
    -I$(top_srcdir)/src/core \
    -I$(top_srcdir)/src/core/interpolation

AM_CFLAGS = \
    $(PIC_CFLAGS) \
    $(OPENMP_CFLAGS) \
    $(MPI_CFLAGS) \
    $(YAXT_CFLAGS) \
    $(NETCDF_CFLAGS) \
    $(LAPACK_CFLAGS)

all_local = manifest.txt

manifest.txt: $(libyac_core_interpolation_a_OBJECTS)
	$(AM_V_GEN):;{ \
	  for obj in $(libyac_core_interpolation_a_OBJECTS); do \
	    echo "$(abs_builddir)/$$obj"; \
	  done; \
	} >$@

MOSTLYCLEANFILES = manifest.txt

all-local: $(all_local)
