# Copyright (c) 2025 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

SUBDIRS = methods operators

AM_TESTSUITE_SUMMARY_HEADER = ' for $(PACKAGE_STRING) ($(subdir))'
if ENABLE_OPENMP
AM_TESTS_ENVIRONMENT = OMP_NUM_THREADS=$${OMP_NUM_THREADS-1}; export OMP_NUM_THREADS;
endif

TEST_EXTENSIONS = .x .sh

test_SCRIPTS_ = \
    test_interp_grid_parallel.sh \
    test_interp_stack_config.sh \
    test_interp_weights_parallel.sh \
    test_interpolation_exchange.sh \
    test_interpolation_gen_config.sh \
    test_interpolation_parallel1.sh \
    test_interpolation_parallel1_c.sh \
    test_interpolation_parallel2.sh \
    test_interpolation_parallel3.sh \
    test_interpolation_parallel4.sh \
    test_interpolation_parallel5.sh \
    test_interpolation_parallel6.sh

# Build programs associated with test scripts:

if TEST_MPI

check_PROGRAMS = \
    test_interp_stack_config.x \
    test_interpolation_exchange.x \
    test_interpolation_gen_config.x \
    test_interpolation_parallel1_c.x \
    test_interpolation_parallel2.x \
    test_interpolation_parallel6.x

if ENABLE_FORTRAN_BINDINGS
check_PROGRAMS += \
    test_interpolation_parallel1.x
endif ENABLE_FORTRAN_BINDINGS

if HAVE_NETCDF

check_PROGRAMS += \
    test_interp_grid_parallel.x \
    test_interp_weights_parallel.x \
    test_interpolation_parallel3.x \
    test_interpolation_parallel4.x \
    test_interpolation_parallel5.x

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
# Run MPI tests one by one - dependencies for main interpolation tests:
#   The following dependencies are generated with
#   $(top_srcdir)/config/mpi_test_deps.sh.
test_interp_weights_parallel.log: test_interp_stack_config.log
test_interp_stack_config.log: test_interpolation_parallel6.log
test_interpolation_parallel6.log: test_interpolation_parallel5.log
test_interpolation_parallel5.log: test_interpolation_parallel4.log
test_interpolation_parallel4.log: test_interpolation_parallel3.log
test_interpolation_parallel3.log: test_interpolation_parallel2.log
test_interpolation_parallel2.log: test_interpolation_parallel1.log
test_interpolation_parallel1.log: test_interpolation_parallel1_c.log
test_interpolation_parallel1_c.log: test_interpolation_gen_config.log
test_interpolation_gen_config.log: test_interpolation_exchange.log
test_interpolation_exchange.log: test_interp_grid_parallel.log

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

AM_FCFLAGS = \
    $(FCPPINC)$(top_srcdir)/tests/common \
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

test_interp_grid_parallel_x_LDADD = $(top_builddir)/src/utils/libyac_utils.a $(LDADD)

test_interp_weights_parallel_x_LDADD = $(top_builddir)/src/utils/libyac_utils.a $(LDADD)

test_interpolation_parallel1_x_LDADD = $(FCLDADD)
test_interpolation_parallel1_x_SOURCES = test_interpolation_parallel1.F90
test_interpolation_parallel1.$(OBJEXT): $(utest_FCDEPS)

# Compile *.F90 without CPPFLAGS, which are normally meant for the C compiler
# and might not be compatible with the Fortran compiler:
FCDEFS = $(FCPPDEF)HAVE_CONFIG_H
DEFAULT_FCINCLUDES = $(FCPPINC).@yac_fcisrc@ $(FCPPINC)$(top_builddir)/src
PPFCCOMPILE = $(FC) $(FCDEFS) $(DEFAULT_FCINCLUDES) $(FCINCLUDES) \
	$(AM_FCFLAGS) $(FCFLAGS)
