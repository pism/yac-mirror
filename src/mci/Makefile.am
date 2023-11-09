#
# @file Makefile.am
#
# @copyright Copyright  (C)  2020 Moritz Hanke <hanke@dkrz.de>
#                                 Rene Redler <rene.redler@mpimet.mpg.de>
#                                 Sergey Kosukhin <sergey.kosukhin@mpimet.mpg.de>
#                                 Teresa Holfeld <teresa.holfeld@zmaw.de>
#                                 Thomas Jahns <jahns@dkrz.de>
#
# @version 1.0
# @author Moritz Hanke <hanke@dkrz.de>
#         Rene Redler <rene.redler@mpimet.mpg.de>
#         Sergey Kosukhin <sergey.kosukhin@mpimet.mpg.de>
#         Thomas Jahns <jahns@dkrz.de>
#
# Keywords:
# Maintainer: Moritz Hanke <hanke@dkrz.de>
#             Rene Redler <rene.redler@mpimet.mpg.de>
#             Sergey Kosukhin <sergey.kosukhin@mpimet.mpg.de>
#             Thomas Jahns <jahns@dkrz.de>
# URL: https://dkrz-sw.gitlab-pages.dkrz.de/yac/
#
# This file is part of YAC.
#
# Redistribution and use in source and binary forms, with or without
# modification, are  permitted provided that the following conditions are
# met:
#
# Redistributions of source code must retain the above copyright notice,
# this list of conditions and the following disclaimer.
#
# Redistributions in binary form must reproduce the above copyright
# notice, this list of conditions and the following disclaimer in the
# documentation and/or other materials provided with the distribution.
#
# Neither the name of the DKRZ GmbH nor the names of its contributors
# may be used to endorse or promote products derived from this software
# without specific prior written permission.
#
# THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS
# IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
# TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A
# PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER
# OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
# EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
# PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
# PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
# LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
# NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
# SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
#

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
        yac_interface.h \
        yac_redirstdout.c

AM_CFLAGS = \
        $(PIC_CFLAGS) \
        $(MPI_CFLAGS) \
        $(YAXT_CFLAGS) \
        $(FYAML_CFLAGS) \
        $(MTIME_CFLAGS) \
        -I$(top_srcdir)/src/core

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
	-rm -f *.$(FCMODEXT) i.*.L *.i manifest.txt

# Compile *.F90 without CPPFLAGS, which are normally meant for the C compiler
# and might not be compatible with the Fortran compiler:
FCDEFS = $(FCPPDEF)HAVE_CONFIG_H
DEFAULT_FCINCLUDES = $(FCPPINC).@yac_fcisrc@ $(FCPPINC)..
PPFCCOMPILE = $(FC) $(FCDEFS) $(DEFAULT_FCINCLUDES) $(FCINCLUDES) \
	$(AM_FCFLAGS) $(FCFLAGS)
