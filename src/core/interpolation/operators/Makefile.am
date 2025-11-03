# Copyright (c) 2024 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

noinst_LIBRARIES = libyac_core_interp_operators.a

libyac_core_interp_operators_a_SOURCES = \
    interp_operator.c \
    interp_operator.h \
    interp_operator_direct.c \
    interp_operator_direct.h \
    interp_operator_direct_mf.c \
    interp_operator_direct_mf.h \
    interp_operator_fixed.c \
    interp_operator_fixed.h \
    interp_operator_internal.h \
    interp_operator_sum_mvp_at_src.c \
    interp_operator_sum_mvp_at_src.h \
    interp_operator_sum_mvp_at_tgt.c \
    interp_operator_sum_mvp_at_tgt.h

AM_CPPFLAGS = \
    -I$(top_builddir)/src \
    -I$(top_srcdir)/src/core \
    -I$(top_srcdir)/src/core/interpolation \
    -I$(top_srcdir)/src/core/interpolation/operators

AM_CFLAGS = \
    $(PIC_CFLAGS) \
    $(OPENMP_CFLAGS) \
    $(MPI_CFLAGS) \
    $(YAXT_CFLAGS) \
    $(NETCDF_CFLAGS) \
    $(LAPACK_CFLAGS)

all_local = manifest.txt

manifest.txt: $(libyac_core_interp_operators_a_OBJECTS)
	$(AM_V_GEN):;{ \
	  for obj in $(libyac_core_interp_operators_a_OBJECTS); do \
	    echo "$(abs_builddir)/$$obj"; \
	  done; \
	} >$@

MOSTLYCLEANFILES = manifest.txt

all-local: $(all_local)
