# Copyright (c) 2024 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

pkgconfigdir = $(libdir)/pkgconfig
nodist_pkgconfig_DATA = pkgconfig/yac-core.pc

nodist_include_HEADERS = yac_config.h

SUBDIRS = core utils

if ENABLE_MCI
nodist_pkgconfig_DATA += pkgconfig/yac-mci.pc

SUBDIRS += mci

if ENABLE_DEPRECATED
nodist_pkgconfig_DATA += pkgconfig/yac.pc

lib_LIBRARIES = libyac.a
# Keep 'make dist' working:
nodist_libyac_a_SOURCES = libyac.c

manifests = core/manifest.txt mci/manifest.txt

libyac.a: $(manifests)
	$(AM_V_at)-rm -f $@
	$(AM_V_AR)$(AR) $(ARFLAGS) $@ `cat $(manifests)`
	$(AM_V_at)$(RANLIB) $@
endif ENABLE_DEPRECATED

endif ENABLE_MCI

if ENABLE_UTILS
nodist_pkgconfig_DATA += pkgconfig/yac-utils.pc
endif ENABLE_UTILS
