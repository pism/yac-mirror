
SUBDIRS = core

SUBDIRS += mci

pkgconfigdir = $(libdir)/pkgconfig
dist_noinst_DATA = pkgconfig/yac.pc.in
nodist_pkgconfig_DATA = pkgconfig/yac.pc

lib_LIBRARIES = libyac.a

libyac_a_LIBADD = core/libyac_core.a mci/libyac_mci.a
libyac_a_SOURCES =

nodist_include_HEADERS = yac_config.h
