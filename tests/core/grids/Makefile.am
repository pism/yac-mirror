# Copyright (c) 2025 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

AM_TESTSUITE_SUMMARY_HEADER = ' for $(PACKAGE_STRING) ($(subdir))'
if ENABLE_OPENMP
AM_TESTS_ENVIRONMENT = OMP_NUM_THREADS=$${OMP_NUM_THREADS-1}; export OMP_NUM_THREADS;
endif

TEST_EXTENSIONS = .x .sh

test_PROGRAMS_ = \
    test_basic_grid.x \
    test_basic_grid_data.x \
    test_dist_grid_utils.x

# Build test programs:
check_PROGRAMS = $(test_PROGRAMS_)  $(xfail_test_PROGRAMS_)

test_SCRIPTS_ = \
    test_basic_grid_parallel.sh \
    test_dist_grid_pair_parallel.sh

# Build programs associated with test scripts:

if TEST_MPI

if HAVE_NETCDF

check_PROGRAMS += \
    test_basic_grid_parallel.x \
    test_dist_grid_pair_parallel.x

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
test_dist_grid_pair_parallel.log: test_basic_grid_parallel.log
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
    $(NETCDF_CFLAGS)

LDADD_COMMON = \
    $(top_builddir)/tests/common/libtest.a \
    $(top_builddir)/src/core/libyac_core.a \
    $(LAPACK_CLIBS) \
    $(NETCDF_CLIBS)

LDADD = $(LDADD_COMMON) $(YAXT_CLIBS) $(MPI_CLIBS) $(RPATH_CFLAGS)

test_dist_grid_pair_parallel_x_LDADD = $(top_builddir)/src/utils/libyac_utils.a $(LDADD)

test_basic_grid_parallel_x_LDADD = $(top_builddir)/src/utils/libyac_utils.a $(LDADD)
