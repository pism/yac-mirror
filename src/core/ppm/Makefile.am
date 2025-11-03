# Copyright (c) 2024 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

noinst_LIBRARIES = libyac_core_ppm.a

libyac_core_ppm_a_SOURCES = \
    core.c \
    core.h \
    ppm_xfuncs.h \
    symprefix.h \
    xmalloc.c \
    xstdio.c

AM_CPPFLAGS = \
    -I$(top_builddir)/src \
    -I$(top_srcdir)/src/core \
    -I$(top_srcdir)/src/core/ppm

AM_CFLAGS = \
    $(PIC_CFLAGS) \
    $(OPENMP_CFLAGS) \
    $(MPI_CFLAGS) \
    $(YAXT_CFLAGS) \
    $(NETCDF_CFLAGS) \
    $(LAPACK_CFLAGS)

all_local = manifest.txt

manifest.txt: $(libyac_core_ppm_a_OBJECTS)
	$(AM_V_GEN):;{ \
	  for obj in $(libyac_core_ppm_a_OBJECTS); do \
	    echo "$(abs_builddir)/$$obj"; \
	  done; \
	} >$@

MOSTLYCLEANFILES = manifest.txt

all-local: $(all_local)
