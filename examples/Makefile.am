noinst_PROGRAMS =

if ENABLE_MCI
if ENABLE_UTILS
if HAVE_NETCDF
noinst_PROGRAMS += \
    OASIS3_MCT_example/OASIS3_MCT_example.x \
    coupling_layer/river/cpl_river.x \
    interpolation_benchmark/toy_scrip.x \
    perf_toy/perf_toy.x \
    toy_atm_ocn/toy_icon_atm.x \
    toy_atm_ocn/toy_icon_ocn.x \
    toy_atm_ocn/toy_mpiom_ocn.x \
    toy_atm_ocn/toy_woa_ocn.x \
    toy_callback/toy_icon_callback.x \
    toy_icon_runoff/toy_icon_runoff_atm.x \
    toy_icon_runoff/toy_icon_runoff_ocn.x \
    toy_multi/toy_multi_unstruct.x \
    toy_multi/toy_multi_unstruct_2.x

# The following executables can be built without NetCDF but do not make sense
# without the executables from the list above:
noinst_PROGRAMS += \
    toy_callback/toy_cube_callback.x \
    toy_multi/toy_multi_cube.x \
    toy_multi/toy_multi_reg2d.x
endif HAVE_NETCDF
endif ENABLE_UTILS
endif ENABLE_MCI

if ENABLE_MCI
if ENABLE_UTILS
noinst_PROGRAMS += \
    toy_atm_ocn/toy_reg2d_atm.x \
    toy_atm_ocn/toy_reg2d_ocn.x \
    toy_coupling/toy_coupling.x
endif ENABLE_UTILS
endif ENABLE_MCI

if ENABLE_MCI
if HAVE_NETCDF
noinst_PROGRAMS += \
    toy_output/toy_output.x
endif HAVE_NETCDF
endif ENABLE_MCI

if ENABLE_MCI
noinst_PROGRAMS += \
    dynamic_config/ocean.x \
    toy_dummy/dummy_atmosphere_c.x \
    toy_dummy/dummy_io_c.x \
    toy_dummy/dummy_ocean_c.x
endif ENABLE_MCI

if ENABLE_MCI
if ENABLE_FORTRAN_BINDINGS
noinst_PROGRAMS += \
    dynamic_config/atmosphere.x \
    toy_dummy/dummy_atmosphere.x \
    toy_dummy/dummy_io.x \
    toy_dummy/dummy_ocean.x
endif ENABLE_FORTRAN_BINDINGS
endif ENABLE_MCI

if ENABLE_UTILS
if HAVE_NETCDF
if ENABLE_FORTRAN_BINDINGS
noinst_PROGRAMS += \
    access_core/access_core.x
endif ENABLE_FORTRAN_BINDINGS
endif HAVE_NETCDF
endif ENABLE_UTILS

if ENABLE_MCI
if ENABLE_UTILS
if HAVE_NETCDF
if ENABLE_FORTRAN_BINDINGS
noinst_PROGRAMS += \
    coupling_layer/atmosphere/cpl_atmosphere.x \
    coupling_layer/ocean/cpl_ocean.x \
    toy_ml_coupling/simulation_component.x
endif ENABLE_FORTRAN_BINDINGS
endif HAVE_NETCDF
endif ENABLE_UTILS
endif ENABLE_MCI

if HAVE_NETCDF
noinst_PROGRAMS += \
    interpolation_benchmark/generate_OASIS_mask_file.x
endif

AM_CPPFLAGS = \
    -I$(top_srcdir)/src/mci \
    -I$(top_builddir)/src/core \
    -I$(top_builddir)/src/utils

AM_CFLAGS = \
    $(OPENMP_CFLAGS) \
    $(MPI_CFLAGS) \
    $(YAXT_CFLAGS) \
    $(NETCDF_CFLAGS) \
    $(FYAML_CFLAGS) \
    $(MTIME_CFLAGS)

AM_FCFLAGS = \
    $(FCMODINC)$(top_builddir)/src/mci \
    $(FCMODINC)$(top_builddir)/src/core \
    $(FCMODINC)$(top_builddir)/src/utils \
    $(MPI_FCFLAGS)

LDADD_COMMON =

if ENABLE_UTILS
LDADD_COMMON += \
    $(top_builddir)/src/utils/libyac_utils.a
endif ENABLE_UTILS

if ENABLE_MCI
LDADD_COMMON += \
    $(top_builddir)/src/mci/libyac_mci.a
endif ENABLE_MCI

LDADD_COMMON += \
    $(top_builddir)/src/pak/libyac_pak.a \
    $(top_builddir)/src/core/libyac_core.a \
    $(LAPACK_CLIBS) \
    $(MTIME_CLIBS) \
    $(FYAML_CLIBS) \
    $(NETCDF_CLIBS) \
    $(YAXT_CLIBS)

LDADD = $(LDADD_COMMON) $(MPI_CLIBS) $(RPATH_CFLAGS)
FCLDADD = $(LDADD_COMMON) $(OPENMP_FCLIBS) $(MPI_FCLIBS) $(RPATH_FCFLAGS)

AM_DEFAULT_SOURCE_EXT = .c
EXTRA_DIST = \
    coupling_layer/output/diagnostic_output.py \
    coupling_layer/radiation/__init__.py \
    coupling_layer/radiation/__main__.py \
    coupling_layer/radiation/coupling/__init__.py \
    coupling_layer/radiation/coupling/coupler.py \
    coupling_layer/radiation/coupling/coupler_base.py \
    coupling_layer/radiation/coupling/coupler_none.py \
    coupling_layer/radiation/coupling/coupler_yac.py \
    coupling_layer/radiation/coupling/coupling.py \
    coupling_layer/radiation/coupling/coupling_atm.py \
    coupling_layer/radiation/coupling/coupling_output.py \
    coupling_layer/radiation/coupling/partner_base.py \
    coupling_layer/radiation/model/__init__.py \
    coupling_layer/radiation/model/grey_radiation.py \
    coupling_layer/radiation/model/grid.py \
    coupling_layer/radiation/model/model.py \
    dynamic_config/output_component.py \
    toy_atm_ocn/toy_common.h

access_core_access_core_x_LDADD = $(FCLDADD)
access_core_access_core_x_SOURCES = access_core/access_core.F90

dynamic_config_atmosphere_x_LDADD = $(FCLDADD)
dynamic_config_atmosphere_x_SOURCES = dynamic_config/atmosphere.F90

toy_dummy_dummy_atmosphere_x_LDADD = $(FCLDADD)
toy_dummy_dummy_atmosphere_x_SOURCES = toy_dummy/dummy_atmosphere.f90

toy_dummy_dummy_io_x_LDADD = $(FCLDADD)
toy_dummy_dummy_io_x_SOURCES = toy_dummy/dummy_io.f90

toy_dummy_dummy_ocean_x_LDADD = $(FCLDADD)
toy_dummy_dummy_ocean_x_SOURCES = toy_dummy/dummy_ocean.f90

# The Fortran module files of every example land in this directory, because
# this is one flat Makefile, so their names have to be unique across all of
# examples/ even where the sources sit in different subdirectories.
if FCMODUC
icon_grid_mod = ICON_GRID_MOD.$(FCMODEXT)
coupler_mod = COUPLER_MOD.$(FCMODEXT)
icon_reader_mod = ICON_READER_MOD.$(FCMODEXT)
atm_coupler_yac_mod = ATM_COUPLER_YAC_MOD.$(FCMODEXT)
atm_coupler_none_mod = ATM_COUPLER_NONE_MOD.$(FCMODEXT)
atm_coupler_mod = ATM_COUPLER_MOD.$(FCMODEXT)
atm_grid_names_mod = ATM_GRID_NAMES_MOD.$(FCMODEXT)
atm_var_list_mod = ATM_VAR_LIST_MOD.$(FCMODEXT)
atm_coupling_ocean_mod = ATM_COUPLING_OCEAN_MOD.$(FCMODEXT)
atm_coupling_river_mod = ATM_COUPLING_RIVER_MOD.$(FCMODEXT)
atm_coupling_radiation_mod = ATM_COUPLING_RADIATION_MOD.$(FCMODEXT)
atm_coupling_output_mod = ATM_COUPLING_OUTPUT_MOD.$(FCMODEXT)
atm_coupling_mod = ATM_COUPLING_MOD.$(FCMODEXT)
ocn_coupler_base_mod = OCN_COUPLER_BASE_MOD.$(FCMODEXT)
ocn_coupler_yac_mod = OCN_COUPLER_YAC_MOD.$(FCMODEXT)
ocn_coupler_none_mod = OCN_COUPLER_NONE_MOD.$(FCMODEXT)
ocn_coupler_mod = OCN_COUPLER_MOD.$(FCMODEXT)
ocn_coupling_atm_mod = OCN_COUPLING_ATM_MOD.$(FCMODEXT)
ocn_coupling_river_mod = OCN_COUPLING_RIVER_MOD.$(FCMODEXT)
ocn_coupling_mod = OCN_COUPLING_MOD.$(FCMODEXT)
else
icon_grid_mod = icon_grid_mod.$(FCMODEXT)
coupler_mod = coupler_mod.$(FCMODEXT)
icon_reader_mod = icon_reader_mod.$(FCMODEXT)
atm_coupler_yac_mod = atm_coupler_yac_mod.$(FCMODEXT)
atm_coupler_none_mod = atm_coupler_none_mod.$(FCMODEXT)
atm_coupler_mod = atm_coupler_mod.$(FCMODEXT)
atm_grid_names_mod = atm_grid_names_mod.$(FCMODEXT)
atm_var_list_mod = atm_var_list_mod.$(FCMODEXT)
atm_coupling_ocean_mod = atm_coupling_ocean_mod.$(FCMODEXT)
atm_coupling_river_mod = atm_coupling_river_mod.$(FCMODEXT)
atm_coupling_radiation_mod = atm_coupling_radiation_mod.$(FCMODEXT)
atm_coupling_output_mod = atm_coupling_output_mod.$(FCMODEXT)
atm_coupling_mod = atm_coupling_mod.$(FCMODEXT)
ocn_coupler_base_mod = ocn_coupler_base_mod.$(FCMODEXT)
ocn_coupler_yac_mod = ocn_coupler_yac_mod.$(FCMODEXT)
ocn_coupler_none_mod = ocn_coupler_none_mod.$(FCMODEXT)
ocn_coupler_mod = ocn_coupler_mod.$(FCMODEXT)
ocn_coupling_atm_mod = ocn_coupling_atm_mod.$(FCMODEXT)
ocn_coupling_river_mod = ocn_coupling_river_mod.$(FCMODEXT)
ocn_coupling_mod = ocn_coupling_mod.$(FCMODEXT)
endif

coupling_layer_mods = \
    $(icon_reader_mod) \
    $(atm_coupler_yac_mod) \
    $(atm_coupler_none_mod) \
    $(atm_coupler_mod) \
    $(atm_grid_names_mod) \
    $(atm_var_list_mod) \
    $(atm_coupling_ocean_mod) \
    $(atm_coupling_river_mod) \
    $(atm_coupling_radiation_mod) \
    $(atm_coupling_output_mod) \
    $(atm_coupling_mod) \
    $(ocn_coupler_base_mod) \
    $(ocn_coupler_yac_mod) \
    $(ocn_coupler_none_mod) \
    $(ocn_coupler_mod) \
    $(ocn_coupling_atm_mod) \
    $(ocn_coupling_river_mod) \
    $(ocn_coupling_mod)

$(icon_reader_mod): coupling_layer/common/icon_reader_mod.$(OBJEXT)
	@if test ! -f $@; then rm -f $<; $(MAKE) $(AM_MAKEFLAGS) $<; fi
$(atm_coupler_yac_mod): coupling_layer/atmosphere/coupling/coupler_yac_mod.$(OBJEXT)
	@if test ! -f $@; then rm -f $<; $(MAKE) $(AM_MAKEFLAGS) $<; fi
$(atm_coupler_none_mod): coupling_layer/atmosphere/coupling/coupler_none_mod.$(OBJEXT)
	@if test ! -f $@; then rm -f $<; $(MAKE) $(AM_MAKEFLAGS) $<; fi
$(atm_coupler_mod): coupling_layer/atmosphere/coupling/coupler_mod.$(OBJEXT)
	@if test ! -f $@; then rm -f $<; $(MAKE) $(AM_MAKEFLAGS) $<; fi
$(atm_grid_names_mod): coupling_layer/atmosphere/model/grid_names_mod.$(OBJEXT)
	@if test ! -f $@; then rm -f $<; $(MAKE) $(AM_MAKEFLAGS) $<; fi
$(atm_var_list_mod): coupling_layer/atmosphere/model/var_list_mod.$(OBJEXT)
	@if test ! -f $@; then rm -f $<; $(MAKE) $(AM_MAKEFLAGS) $<; fi
$(atm_coupling_ocean_mod): coupling_layer/atmosphere/coupling/coupling_ocean_mod.$(OBJEXT)
	@if test ! -f $@; then rm -f $<; $(MAKE) $(AM_MAKEFLAGS) $<; fi
$(atm_coupling_river_mod): coupling_layer/atmosphere/coupling/coupling_river_mod.$(OBJEXT)
	@if test ! -f $@; then rm -f $<; $(MAKE) $(AM_MAKEFLAGS) $<; fi
$(atm_coupling_radiation_mod): coupling_layer/atmosphere/coupling/coupling_radiation_mod.$(OBJEXT)
	@if test ! -f $@; then rm -f $<; $(MAKE) $(AM_MAKEFLAGS) $<; fi
$(atm_coupling_output_mod): coupling_layer/atmosphere/coupling/coupling_output_mod.$(OBJEXT)
	@if test ! -f $@; then rm -f $<; $(MAKE) $(AM_MAKEFLAGS) $<; fi
$(atm_coupling_mod): coupling_layer/atmosphere/coupling/coupling_mod.$(OBJEXT)
	@if test ! -f $@; then rm -f $<; $(MAKE) $(AM_MAKEFLAGS) $<; fi
$(ocn_coupler_base_mod): coupling_layer/ocean/coupling/coupler_base_mod.$(OBJEXT)
	@if test ! -f $@; then rm -f $<; $(MAKE) $(AM_MAKEFLAGS) $<; fi
$(ocn_coupler_yac_mod): coupling_layer/ocean/coupling/coupler_yac_mod.$(OBJEXT)
	@if test ! -f $@; then rm -f $<; $(MAKE) $(AM_MAKEFLAGS) $<; fi
$(ocn_coupler_none_mod): coupling_layer/ocean/coupling/coupler_none_mod.$(OBJEXT)
	@if test ! -f $@; then rm -f $<; $(MAKE) $(AM_MAKEFLAGS) $<; fi
$(ocn_coupler_mod): coupling_layer/ocean/coupling/coupler_mod.$(OBJEXT)
	@if test ! -f $@; then rm -f $<; $(MAKE) $(AM_MAKEFLAGS) $<; fi
$(ocn_coupling_atm_mod): coupling_layer/ocean/coupling/coupling_atm_mod.$(OBJEXT)
	@if test ! -f $@; then rm -f $<; $(MAKE) $(AM_MAKEFLAGS) $<; fi
$(ocn_coupling_river_mod): coupling_layer/ocean/coupling/coupling_river_mod.$(OBJEXT)
	@if test ! -f $@; then rm -f $<; $(MAKE) $(AM_MAKEFLAGS) $<; fi
$(ocn_coupling_mod): coupling_layer/ocean/coupling/coupling_mod.$(OBJEXT)
	@if test ! -f $@; then rm -f $<; $(MAKE) $(AM_MAKEFLAGS) $<; fi

coupling_layer_atmosphere_cpl_atmosphere_x_LDADD = $(FCLDADD)
coupling_layer_atmosphere_cpl_atmosphere_x_SOURCES = \
    coupling_layer/common/icon_reader_mod.F90 \
    coupling_layer/atmosphere/coupling/coupler_yac_mod.F90 \
    coupling_layer/atmosphere/coupling/coupler_none_mod.F90 \
    coupling_layer/atmosphere/coupling/coupler_mod.F90 \
    coupling_layer/atmosphere/model/grid_names_mod.F90 \
    coupling_layer/atmosphere/model/var_list_mod.F90 \
    coupling_layer/atmosphere/coupling/coupling_ocean_mod.F90 \
    coupling_layer/atmosphere/coupling/coupling_river_mod.F90 \
    coupling_layer/atmosphere/coupling/coupling_radiation_mod.F90 \
    coupling_layer/atmosphere/coupling/coupling_output_mod.F90 \
    coupling_layer/atmosphere/coupling/coupling_mod.F90 \
    coupling_layer/atmosphere/model/model.F90

coupling_layer_ocean_cpl_ocean_x_LDADD = $(FCLDADD)
coupling_layer_ocean_cpl_ocean_x_SOURCES = \
    coupling_layer/common/icon_reader_mod.F90 \
    coupling_layer/ocean/coupling/coupler_base_mod.F90 \
    coupling_layer/ocean/coupling/coupler_yac_mod.F90 \
    coupling_layer/ocean/coupling/coupler_none_mod.F90 \
    coupling_layer/ocean/coupling/coupler_mod.F90 \
    coupling_layer/ocean/coupling/coupling_atm_mod.F90 \
    coupling_layer/ocean/coupling/coupling_river_mod.F90 \
    coupling_layer/ocean/coupling/coupling_mod.F90 \
    coupling_layer/ocean/model/model.F90

coupling_layer_river_cpl_river_x_CPPFLAGS = \
    $(AM_CPPFLAGS) -I$(srcdir)/coupling_layer/common \
    -I$(srcdir)/coupling_layer/river/coupling
coupling_layer_river_cpl_river_x_SOURCES = \
    coupling_layer/common/icon_reader.c \
    coupling_layer/common/icon_reader.h \
    coupling_layer/river/coupling/coupler.c \
    coupling_layer/river/coupling/coupler.h \
    coupling_layer/river/coupling/coupling.c \
    coupling_layer/river/coupling/coupling.h \
    coupling_layer/river/coupling/coupling_atm.c \
    coupling_layer/river/coupling/coupling_atm.h \
    coupling_layer/river/coupling/coupling_ocn.c \
    coupling_layer/river/coupling/coupling_ocn.h \
    coupling_layer/river/model/model.c

coupling_layer/atmosphere/coupling/coupler_yac_mod.$(OBJEXT): $(icon_reader_mod)
coupling_layer/atmosphere/coupling/coupler_none_mod.$(OBJEXT): $(icon_reader_mod)
coupling_layer/atmosphere/coupling/coupler_mod.$(OBJEXT): \
    $(atm_coupler_yac_mod) $(atm_coupler_none_mod)
coupling_layer/atmosphere/coupling/coupling_mod.$(OBJEXT): \
    $(icon_reader_mod) $(atm_coupler_mod) $(atm_grid_names_mod) \
    $(atm_var_list_mod) $(atm_coupling_ocean_mod) \
    $(atm_coupling_river_mod) $(atm_coupling_radiation_mod) \
    $(atm_coupling_output_mod)
coupling_layer/atmosphere/coupling/coupling_ocean_mod.$(OBJEXT): \
    $(atm_coupler_mod) $(atm_grid_names_mod)
coupling_layer/atmosphere/coupling/coupling_river_mod.$(OBJEXT): \
    $(atm_coupler_mod) $(atm_grid_names_mod)
coupling_layer/atmosphere/coupling/coupling_radiation_mod.$(OBJEXT): \
    $(atm_coupler_mod)
coupling_layer/atmosphere/coupling/coupling_output_mod.$(OBJEXT): \
    $(atm_coupler_mod) $(atm_var_list_mod)
coupling_layer/atmosphere/model/model.$(OBJEXT): \
    $(icon_reader_mod) $(atm_coupler_mod) $(atm_coupling_mod) \
    $(atm_grid_names_mod) $(atm_var_list_mod) \
    $(atm_coupling_ocean_mod) $(atm_coupling_river_mod) \
    $(atm_coupling_radiation_mod) $(atm_coupling_output_mod)

coupling_layer/ocean/coupling/coupler_base_mod.$(OBJEXT): $(icon_reader_mod)
coupling_layer/ocean/coupling/coupler_yac_mod.$(OBJEXT): \
    $(icon_reader_mod) $(ocn_coupler_base_mod)
coupling_layer/ocean/coupling/coupler_none_mod.$(OBJEXT): \
    $(icon_reader_mod) $(ocn_coupler_base_mod)
coupling_layer/ocean/coupling/coupler_mod.$(OBJEXT): \
    $(icon_reader_mod) $(ocn_coupler_base_mod) $(ocn_coupler_yac_mod) \
    $(ocn_coupler_none_mod)
coupling_layer/ocean/coupling/coupling_mod.$(OBJEXT): \
    $(icon_reader_mod) $(ocn_coupler_mod) $(ocn_coupling_atm_mod) \
    $(ocn_coupling_river_mod)
coupling_layer/ocean/coupling/coupling_atm_mod.$(OBJEXT): $(ocn_coupler_mod)
coupling_layer/ocean/coupling/coupling_river_mod.$(OBJEXT): $(ocn_coupler_mod)
coupling_layer/ocean/model/model.$(OBJEXT): \
    $(icon_reader_mod) $(ocn_coupler_mod) $(ocn_coupling_mod) \
    $(ocn_coupling_atm_mod) $(ocn_coupling_river_mod)

$(icon_grid_mod): toy_ml_coupling/icon_grid_mod.$(OBJEXT)
	@if test ! -f $@; then rm -f $<; $(MAKE) $(AM_MAKEFLAGS) $<; fi

$(coupler_mod): toy_ml_coupling/coupler_mod.$(OBJEXT)
	@if test ! -f $@; then rm -f $<; $(MAKE) $(AM_MAKEFLAGS) $<; fi

toy_ml_coupling_simulation_component_x_LDADD = $(FCLDADD)
toy_ml_coupling_simulation_component_x_SOURCES = \
    toy_ml_coupling/icon_grid_mod.F90 \
    toy_ml_coupling/coupler_mod.F90 \
    toy_ml_coupling/simulation_component.F90

toy_ml_coupling/coupler_mod.$(OBJEXT): $(icon_grid_mod)
toy_ml_coupling/simulation_component.$(OBJEXT): $(icon_grid_mod) $(coupler_mod)

toy_multi_toy_multi_cube_x_SOURCES = \
    toy_multi/toy_multi_common.c \
    toy_multi/toy_multi_common.h \
    toy_multi/toy_multi_cube.c

toy_multi_toy_multi_reg2d_x_SOURCES = \
    toy_multi/toy_multi_common.c \
    toy_multi/toy_multi_common.h \
    toy_multi/toy_multi_reg2d.c

toy_multi_toy_multi_unstruct_2_x_SOURCES = \
    toy_multi/toy_multi_common.c \
    toy_multi/toy_multi_common.h \
    toy_multi/toy_multi_unstruct_2.c

toy_multi_toy_multi_unstruct_x_SOURCES = \
    toy_multi/toy_multi_common.c \
    toy_multi/toy_multi_common.h \
    toy_multi/toy_multi_unstruct.c

perf_toy_perf_toy_x_SOURCES = \
    perf_toy/perf_toy_common.c \
    perf_toy/perf_toy_common.h \
    perf_toy/perf_toy_cube.c \
    perf_toy/perf_toy_cube.h \
    perf_toy/perf_toy_icon.c \
    perf_toy/perf_toy_icon.h \
    perf_toy/perf_toy_main.c

toy_output_toy_output_x_SOURCES = toy_output/toy_output.c

clean-local:
	-rm -f */*.vtk $(icon_grid_mod) $(coupler_mod) $(coupling_layer_mods)

# Compile *.F90 without CPPFLAGS, which are normally meant for the C compiler
# and might not be compatible with the Fortran compiler:
# USE_COUPLER_YAC selects the implementation
# atmosphere/coupling/coupler_mod.F90 re-exports, and HAVE_YAC says that
# implementation may call the library it wraps -- which it may, since these
# examples are only built when the MCI is.
# It is set for every Fortran example of this flat Makefile because there
# is no per-target way to set it that does not rename the objects the
# dependency rules above are written against; only that one file reads it.
FCDEFS = $(FCPPDEF)HAVE_CONFIG_H $(FCPPDEF)USE_COUPLER_YAC $(FCPPDEF)HAVE_YAC
DEFAULT_FCINCLUDES = $(FCPPINC).@yac_fcisrc@ $(FCPPINC)$(top_builddir)/src
PPFCCOMPILE = $(FC) $(FCDEFS) $(DEFAULT_FCINCLUDES) $(FCINCLUDES) \
	$(AM_FCFLAGS) $(FCFLAGS)
