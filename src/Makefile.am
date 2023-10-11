
SUBDIRS = core

pkgconfigdir = $(libdir)/pkgconfig
dist_noinst_DATA = pkgconfig/yac.pc.in
nodist_pkgconfig_DATA = pkgconfig/yac.pc

if !ENABLE_LIB_CORE_ONLY
SUBDIRS += mci

lib_LIBRARIES = libyac.a

libyac_a_LIBADD = core/libyac_core.a mci/libyac_mci.a
libyac_a_SOURCES =
endif


nodist_include_HEADERS = yac_config.h
