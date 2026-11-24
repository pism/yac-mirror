SUBDIRS = grids interpolation ppm

lib_LIBRARIES = libyac_core.a

nodist_include_HEADERS = \
    yac_core.h

if ENABLE_FORTRAN_BINDINGS

if FCMODUC
yac_core_mod = YAC_CORE.$(FCMODEXT)
else
yac_core_mod = yac_core.$(FCMODEXT)
endif

nodist_include_HEADERS += \
    $(yac_core_mod)

endif ENABLE_FORTRAN_BINDINGS

libyac_core_a_SOURCES = \
    area.c \
    area.h \
    block_partition.c \
    block_partition.h \
    bnd_circle.c \
    bnd_triangle.c \
    check_overlap.c \
    clipping.c \
    clipping.h \
    collection_selection.c \
    collection_selection.h \
    collection_selection_internal.h \
    core_version.c \
    core_version.h \
    dist_sort.c \
    dist_sort.h \
    ensure_array_size.c \
    ensure_array_size.h \
    feenableexcept.h \
    field_data.c \
    field_data.h \
    field_data_set.c \
    field_data_set.h \
    geometry.h \
    instrument.c \
    instrument.h \
    instrument_internal.h \
    intersection.c \
    interval_tree.c \
    interval_tree.h \
    io_utils.c \
    io_utils.h \
    location.c \
    location.h \
    mergesort.c \
    parameter/param.c \
    parameter/param.h \
    parameter/param_internal.h \
    parameter/param_bool.c \
    parameter/param_bool.h \
    parameter/param_dble.c \
    parameter/param_dble.h \
    parameter/param_angle.c \
    parameter/param_angle.h \
    parameter/param_distance.c \
    parameter/param_distance.h \
    parameter/param_enum.c \
    parameter/param_enum.h \
    parameter/param_int.c \
    parameter/param_int.h \
    parameter/param_list.c \
    parameter/param_list.h \
    parameter/param_oneof.c \
    parameter/param_oneof.h \
    parameter/param_str.c \
    parameter/param_str.h \
    parameter/param_struct.c \
    parameter/param_struct.h \
    parameter/param_utils.c \
    parameter/param_utils.h \
    point_selection.c \
    point_selection.h \
    proc_sphere_part.c \
    proc_sphere_part.h \
    quicksort.c \
    quicksort_template.h \
    quicksort_template_2.h \
    remote_point.c \
    remote_point.h \
    sphere_part.c \
    sphere_part.h \
    unique_index_template.h \
    utils_common.h \
    utils_core.c \
    utils_core.h \
    yac_assert.h \
    yac_lapack_interface.c \
    yac_lapack_interface.h \
    yac_mpi.c \
    yac_mpi.h \
    yac_core_version_check.h \
    yac_mpi_common.h \
    yac_mpi_internal.h \
    yac_types.h \
    yac_xmap.c \
    yac_xmap.h

if ENABLE_FORTRAN_BINDINGS
libyac_core_a_SOURCES += \
    yac_core.F90
endif ENABLE_FORTRAN_BINDINGS

yac_core_h_headers = \
    yac_core_version_check.h \
    core_version.h \
    yac_mpi.h \
    yac_types.h \
    grids/grid_cell.h \
    grids/basic_grid_data.h \
    location.h \
    field_data.h \
    grids/basic_grid.h \
    grids/dist_grid.h \
    interpolation/interp_grid.h \
    point_selection.h \
    instrument.h \
    interpolation/methods/interp_method.h \
    interpolation/methods/interp_method_avg.h \
    interpolation/methods/interp_method_check.h \
    interpolation/methods/interp_method_config.h \
    interpolation/methods/interp_method_conserv.h \
    interpolation/methods/interp_method_creep.h \
    interpolation/methods/interp_method_dnn.h \
    interpolation/methods/interp_method_ncc.h \
    interpolation/methods/interp_method_nnn.h \
    interpolation/methods/interp_method_fixed.h \
    interpolation/methods/interp_method_file.h \
    interpolation/methods/interp_method_hcsbb.h \
    interpolation/methods/interp_method_spmap.h \
    interpolation/methods/interp_method_callback.h \
    interpolation/interp_stack_config.h \
    interpolation/interpolation.h \
    interpolation/interp_weights.h \
    interpolation/interpolation_gen_config.h \
    collection_selection.h \
    yac_assert.h \
    io_utils.h \
    ppm/symprefix.h \
    ppm/core.h

AM_CPPFLAGS = \
    -I$(top_builddir)/src

AM_CFLAGS = \
    $(PIC_CFLAGS) \
    $(OPENMP_CFLAGS) \
    $(MPI_CFLAGS) \
    $(YAXT_CFLAGS) \
    $(NETCDF_CFLAGS) \
    $(LAPACK_CFLAGS)

AM_FCFLAGS = $(PIC_FCFLAGS)

if ENABLE_FORTRAN_BINDINGS
$(yac_core_mod): yac_core.$(OBJEXT)
	@if test ! -f $@; then rm -f $<; $(MAKE) $(AM_MAKEFLAGS) $<; fi
endif ENABLE_FORTRAN_BINDINGS

all_local =

if ENABLE_DEPRECATED

if ENABLE_FORTRAN_BINDINGS

if FCMODUC
mo_yac_core_mod = MO_YAC_CORE.$(FCMODEXT)
else
mo_yac_core_mod = mo_yac_core.$(FCMODEXT)
endif

nodist_include_HEADERS += \
    $(mo_yac_core_mod)

libyac_core_a_SOURCES += yac_core_deprecated.f90

yac_core_deprecated.$(OBJEXT): $(yac_core_mod)

$(mo_yac_core_mod): yac_core_deprecated.$(OBJEXT)
	@if test ! -f $@; then rm -f $<; $(MAKE) $(AM_MAKEFLAGS) $<; fi

endif ENABLE_FORTRAN_BINDINGS

endif ENABLE_DEPRECATED

all_local += manifest.txt

manifest.txt: $(libyac_core_a_OBJECTS)
	$(AM_V_GEN):;{ \
	  for obj in $(libyac_core_a_OBJECTS); do \
	    echo "$(abs_builddir)/$$obj"; \
	  done; \
	} >$@

MOSTLYCLEANFILES = manifest.txt

manifests = \
    manifest.txt \
    grids/manifest.txt \
    interpolation/manifest.txt \
    interpolation/operators/manifest.txt \
    interpolation/methods/manifest.txt \
    ppm/manifest.txt


libyac_core.a: $(manifests)
	$(AM_V_at)-rm -f $@
	$(AM_V_AR)$(AR) $(ARFLAGS) $@ `cat $(manifests)`
	$(AM_V_at)$(RANLIB) $@

all_local += yac_core.h

# REUSE-IgnoreStart
yac_core.h: $(yac_core_h_headers)
	$(AM_V_GEN):;{ \
	echo '// Copyright (c) 2024 The YAC Authors'; \
	echo '//'; \
	echo '// SPDX-License-Identifier: BSD-3-Clause'; \
	echo ''; \
	echo '#ifndef YAC_CORE_H'; \
	echo '#define YAC_CORE_H'; \
	echo ''; \
	echo '#include "yac_config.h"'; \
	echo ''; \
	for f in $(yac_core_h_headers); do \
	  echo "// $$f"; \
	  sed '1,\|^// YAC PUBLIC HEADER START$$|d;\|^// YAC PUBLIC HEADER STOP$$|,$$d' `test -f "$$f" || echo '$(srcdir)/'`"$$f"; \
	  echo ''; \
	done; \
	echo '#endif // YAC_CORE_H'; \
	} >$@
# REUSE-IgnoreEnd

all-local: $(all_local)

mostlyclean-local:
	rm -f yac_core.h
@ENABLE_FORTRAN_BINDINGS_TRUE@	rm -f *.$(FCMODEXT)

# Compile *.F90 without CPPFLAGS, which are normally meant for the C compiler
# and might not be compatible with the Fortran compiler:
FCDEFS = $(FCPPDEF)HAVE_CONFIG_H
DEFAULT_FCINCLUDES = $(FCPPINC).@yac_fcisrc@ $(FCPPINC)$(top_builddir)/src
PPFCCOMPILE = $(FC) $(FCDEFS) $(DEFAULT_FCINCLUDES) $(FCINCLUDES) \
	$(AM_FCFLAGS) $(FCFLAGS)
