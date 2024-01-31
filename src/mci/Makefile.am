# Copyright (c) 2024 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

lib_LIBRARIES = libyac_mci.a

include_HEADERS = yac_interface.h

if FCMODUC
mo_yac_finterface_mod = MO_YAC_FINTERFACE.$(FCMODEXT)
else
mo_yac_finterface_mod = mo_yac_finterface.$(FCMODEXT)
endif

nodist_include_HEADERS = $(mo_yac_finterface_mod)

libyac_mci_a_SOURCES = \
    component.c \
    component.h \
    config_yaml.c \
    config_yaml.h \
    couple_config.c \
    couple_config.h \
    event.c \
    event.h \
    fields.c \
    fields.h \
    instance.c \
    instance.h \
    mo_yac_finterface.F90 \
    mpi_handshake.c \
    mpi_handshake.h \
    utils_mci.h \
    version.h \
    yac_finterface.F90 \
    yac_interface.c \
    yac_interface.h

AM_CPPFLAGS = \
    -I$(top_srcdir)/src/core \
    -I$(top_builddir)/src/core

AM_CFLAGS = \
    $(PIC_CFLAGS) \
    $(MPI_CFLAGS) \
    $(YAXT_CFLAGS) \
    $(NETCDF_CFLAGS) \
    $(FYAML_CFLAGS) \
    $(MTIME_CFLAGS)

AM_FCFLAGS = $(PIC_FCFLAGS)

yac_finterface.$(OBJEXT): $(mo_yac_finterface_mod)
$(mo_yac_finterface_mod): mo_yac_finterface.$(OBJEXT)
	@if test ! -f $@; then rm -f $<; $(MAKE) $<; fi

all-local: manifest.txt

manifest.txt: $(libyac_mci_a_OBJECTS)
	$(AM_V_GEN):;{ \
	  for obj in $(libyac_mci_a_OBJECTS); do \
	    echo "$(abs_builddir)/$$obj"; \
	  done; \
	} >$@

mostlyclean-local:
	-rm -f *.$(FCMODEXT) manifest.txt

# Compile *.F90 without CPPFLAGS, which are normally meant for the C compiler
# and might not be compatible with the Fortran compiler:
FCDEFS = $(FCPPDEF)HAVE_CONFIG_H
DEFAULT_FCINCLUDES = $(FCPPINC).@yac_fcisrc@ $(FCPPINC)..
PPFCCOMPILE = $(FC) $(FCDEFS) $(DEFAULT_FCINCLUDES) $(FCINCLUDES) \
	$(AM_FCFLAGS) $(FCFLAGS)
