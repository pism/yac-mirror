# Copyright (c) 2025 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

AM_TESTSUITE_SUMMARY_HEADER = ' for $(PACKAGE_STRING) ($(subdir))'
if ENABLE_OPENMP
AM_TESTS_ENVIRONMENT = OMP_NUM_THREADS=$${OMP_NUM_THREADS-1}; export OMP_NUM_THREADS;
endif

TEST_EXTENSIONS = .x .sh

test_SCRIPTS_ = \
    test_interp_operator_direct.sh \
    test_interp_operator_direct_mf.sh \
    test_interp_operator_fixed.sh \
    test_interp_operator_sum_mvp_at_src.sh \
    test_interp_operator_sum_mvp_at_tgt.sh

# Build programs associated with test scripts:

if TEST_MPI

check_PROGRAMS = \
    test_interp_operator_direct.x \
    test_interp_operator_direct_mf.x \
    test_interp_operator_fixed.x \
    test_interp_operator_sum_mvp_at_src.x \
    test_interp_operator_sum_mvp_at_tgt.x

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
# Run MPI tests one by one - dependencies for interpolation operators tests:
#   The following dependencies are generated with
#   $(top_srcdir)/config/mpi_test_deps.sh.
test_interp_operator_sum_mvp_at_tgt.log: test_interp_operator_sum_mvp_at_src.log
test_interp_operator_sum_mvp_at_src.log: test_interp_operator_fixed.log
test_interp_operator_fixed.log: test_interp_operator_direct.log
test_interp_operator_direct.log: test_interp_operator_direct_mf.log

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
