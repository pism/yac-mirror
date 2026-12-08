SUBDIRS = grids interpolation

AM_TESTSUITE_SUMMARY_HEADER = ' for $(PACKAGE_STRING) ($(subdir))'
if ENABLE_OPENMP
AM_TESTS_ENVIRONMENT = OMP_NUM_THREADS=$${OMP_NUM_THREADS-1}; export OMP_NUM_THREADS;
endif

TEST_EXTENSIONS = .x .sh

test_PROGRAMS_ = \
    test_angle.x \
    test_area.x \
    test_block_partition.x \
    test_bnd_sphere_part.x \
    test_bnd_triangle.x \
    test_cell_bnd_circle.x \
    test_circle.x \
    test_clipping.x \
    test_compute_overlap_area.x \
    test_gcxgc.x \
    test_gcxlatc.x \
    test_geometry.x \
    test_instrument.x \
    test_interval_tree.x \
    test_io_utils.x \
    test_lapack.x \
    test_lat_clipping.x \
    test_latcxlatc.x \
    test_loncxlatc.x \
    test_loncxlonc.x \
    test_mergesort.x \
    test_param.x \
    test_partial_areas.x \
    test_point_in_cell.x \
    test_point_sphere_part.x \
    test_pxgc.x \
    test_quicksort.x

# Build test programs:
check_PROGRAMS = $(test_PROGRAMS_) $(xfail_test_PROGRAMS_)

test_SCRIPTS_ = \
    test_abort_with_handler.sh \
    test_block_redist.sh \
    test_collection_selection.sh \
    test_core_version.sh \
    test_dist_sort.sh \
    test_expect_abort.sh \
    test_fortran_api.sh \
    test_group_comm.sh \
    test_io_config.sh \
    test_mpi_finalize.sh \
    test_utils_common.sh \
    test_openmp.sh \
    test_param_utils.sh \
    test_point_selection.sh \
    test_proc_sphere_part_parallel.sh \
    test_yac_mpi.sh \
    test_yac_xmap.sh

xfail_test_SCRIPTS_ = \
    test_mpi_error.sh

# Build programs associated with test scripts:

check_PROGRAMS += \
    test_openmp.x

if ENABLE_FORTRAN_BINDINGS
check_PROGRAMS += \
    test_core_version.x
endif ENABLE_FORTRAN_BINDINGS

if TEST_MPI

check_PROGRAMS += \
    test_abort_with_handler.x \
    test_block_redist.x \
    test_collection_selection.x \
    test_dist_sort.x \
    test_expect_abort.x \
    test_group_comm.x \
    test_io_config.x \
    test_utils_common.x \
    test_mpi_error.x \
    test_mpi_finalize.x \
    test_param_utils.x \
    test_point_selection.x \
    test_proc_sphere_part_parallel.x \
    test_yac_mpi.x \
    test_yac_xmap.x

if HAVE_NETCDF

if ENABLE_FORTRAN_BINDINGS
check_PROGRAMS += \
    test_fortran_api.x
endif ENABLE_FORTRAN_BINDINGS

endif HAVE_NETCDF

endif TEST_MPI

TESTS = \
    $(test_PROGRAMS_) \
    $(test_SCRIPTS_) \
    $(xfail_test_PROGRAMS_) \
    $(xfail_test_SCRIPTS_)

XFAIL_TESTS = \
    $(xfail_test_PROGRAMS_) \
    $(xfail_test_SCRIPTS_)

if TEST_MPI
if !ENABLE_CONCURRENT_MPI_TESTS
# Run MPI tests one by one:
#   The following dependencies are generated with
#   $(top_srcdir)/config/mpi_test_deps.sh.
test_yac_xmap.log: test_yac_mpi.log
test_yac_mpi.log: test_utils_common.log
test_utils_common.log: test_proc_sphere_part_parallel.log
test_proc_sphere_part_parallel.log: test_point_selection.log
test_point_selection.log: test_param_utils.log
test_param_utils.log: test_mpi_finalize.log
test_mpi_finalize.log: test_mpi_error.log
test_mpi_error.log: test_io_config.log
test_io_config.log: test_group_comm.log
test_group_comm.log: test_fortran_api.log
test_fortran_api.log: test_expect_abort.log
test_expect_abort.log: test_dist_sort.log
test_dist_sort.log: test_collection_selection.log
test_collection_selection.log: test_block_redist.log
test_block_redist.log: test_abort_with_handler.log
endif !ENABLE_CONCURRENT_MPI_TESTS
endif TEST_MPI

AM_CPPFLAGS = \
    -I$(top_srcdir)/src/core \
    -I$(top_srcdir)/src/utils \
    -I$(top_srcdir)/tests/common

AM_CFLAGS = \
    $(OPENMP_CFLAGS) \
    $(MPI_CFLAGS) \
    $(YAXT_CFLAGS) \
    $(NETCDF_CFLAGS) \
    $(LAPACK_CFLAGS)

AM_FCFLAGS = \
    $(FCPPINC)$(top_srcdir)/tests/common \
    $(FCPPINC)$(top_srcdir)/src/core \
    $(FCMODINC)$(top_builddir)/tests/common \
    $(FCMODINC)$(top_builddir)/src/core \
    $(MPI_FCFLAGS)

LDADD_COMMON = \
    $(top_builddir)/tests/common/libtest.a \
    $(top_builddir)/src/core/libyac_core.a \
    $(LAPACK_CLIBS) \
    $(NETCDF_CLIBS)

LDADD = $(LDADD_COMMON) $(YAXT_CLIBS) $(MPI_CLIBS) $(RPATH_CFLAGS)
FCLDADD = $(LDADD_COMMON) $(OPENMP_FCLIBS) $(YAXT_CLIBS) $(MPI_FCLIBS) $(RPATH_FCFLAGS)

if ENABLE_FORTRAN_BINDINGS

if FCMODUC
utest_mod = UTEST.$(FCMODEXT)
else
utest_mod = utest.$(FCMODEXT)
endif

utest_FCDEPS = \
    $(top_builddir)/tests/common/$(utest_mod) \
    $(top_builddir)/tests/common/test_macros.inc

endif ENABLE_FORTRAN_BINDINGS

test_fortran_api_x_LDADD = $(FCLDADD)
test_fortran_api_x_SOURCES = test_fortran_api.F90
test_fortran_api.$(OBJEXT): $(utest_FCDEPS)

test_core_version_x_LDADD = $(FCLDADD)
test_core_version_x_SOURCES = test_core_version.F90
test_core_version.$(OBJEXT): $(utest_FCDEPS) ../../src/yac_config.h

test_gcxgc_x_SOURCES = test_gcxgc.c test_cxc.c test_cxc.h

test_gcxlatc_x_SOURCES = test_gcxlatc.c test_cxc.c test_cxc.h

test_latcxlatc_x_SOURCES = test_latcxlatc.c test_cxc.c test_cxc.h

test_loncxlatc_x_SOURCES = test_loncxlatc.c test_cxc.c test_cxc.h

test_loncxlonc_x_SOURCES = test_loncxlonc.c test_cxc.c test_cxc.h

test_pxgc_x_SOURCES = test_pxgc.c test_cxc.c test_cxc.h

# Compile *.F90 without CPPFLAGS, which are normally meant for the C compiler
# and might not be compatible with the Fortran compiler:
FCDEFS = $(FCPPDEF)HAVE_CONFIG_H
DEFAULT_FCINCLUDES = $(FCPPINC).@yac_fcisrc@ $(FCPPINC)$(top_builddir)/src
PPFCCOMPILE = $(FC) $(FCDEFS) $(DEFAULT_FCINCLUDES) $(FCINCLUDES) \
	$(AM_FCFLAGS) $(FCFLAGS)
