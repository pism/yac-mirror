# Copyright (c) 2024 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

lib_LIBRARIES = libyac_utils.a

include_HEADERS = \
    yac_utils.h

if FCMODUC
mo_yac_utils_mod = MO_YAC_UTILS.$(FCMODEXT)
else
mo_yac_utils_mod = mo_yac_utils.$(FCMODEXT)
endif

nodist_include_HEADERS = $(mo_yac_utils_mod)

libyac_utils_a_SOURCES = \
    duplicate_stencils.c \
    duplicate_stencils.h \
    generate_cubed_sphere.c \
    generate_cubed_sphere.h \
    generate_reg2d.c \
    generate_reg2d.h \
    grid2vtk.c \
    grid2vtk.h \
    mo_yac_utils.F90 \
    read_cube_csv_grid.c \
    read_cube_csv_grid.h \
    read_fesom_grid.c \
    read_fesom_grid.h \
    read_grid.c \
    read_grid.h \
    read_icon_grid.c \
    read_icon_grid.h \
    read_mpiom_grid.c \
    read_mpiom_grid.h \
    read_scrip_grid.c \
    read_scrip_grid.h \
    read_woa_data.c \
    read_woa_data.h \
    test_function.c \
    test_function.h \
    vtk_output.c \
    vtk_output.h

utils_headers = \
    generate_cubed_sphere.h \
    generate_reg2d.h \
    grid2vtk.h \
    read_cube_csv_grid.h \
    test_function.h \
    vtk_output.h \
    read_grid.h \
    read_fesom_grid.h \
    read_icon_grid.h \
    read_mpiom_grid.h \
    read_scrip_grid.h \
    read_woa_data.h \
    duplicate_stencils.h

AM_CPPFLAGS = \
    -I$(top_srcdir)/src/core \
    -I$(top_builddir)/src \
    -I$(top_srcdir)/src/core \
    -I$(top_builddir)/src/core

AM_CFLAGS = \
    $(PIC_CFLAGS) \
    $(MPI_CFLAGS) \
    $(YAXT_CFLAGS) \
    $(NETCDF_CFLAGS)

AM_FCFLAGS = $(PIC_FCFLAGS)

$(mo_yac_utils_mod): mo_yac_utils.$(OBJEXT)
	@if test ! -f $@; then rm -f $<; $(MAKE) $<; fi

all-local: yac_utils.h

yac_utils.h: $(utils_headers)
	echo "#include \"yac_core.h\"" > $@
	{ for f in $(utils_headers); do \
	    echo "// $$f"; \
	    grep -v "#include \"" "$(abs_top_srcdir)/contrib/$$f"; \
	    echo ""; \
	  done; \
	} >> $@

mostlyclean-local:
	-rm -f *.$(FCMODEXT) yac_utils.h

# Compile *.F90 without CPPFLAGS, which are normally meant for the C compiler
# and might not be compatible with the Fortran compiler:
FCDEFS = $(FCPPDEF)HAVE_CONFIG_H
DEFAULT_FCINCLUDES = $(FCPPINC). $(FCPPINC)../src @yac_fcisrc@
PPFCCOMPILE = $(FC) $(FCDEFS) $(DEFAULT_FCINCLUDES) $(FCINCLUDES) \
	$(AM_FCFLAGS) $(FCFLAGS)
