AM_TESTSUITE_SUMMARY_HEADER = ' for $(PACKAGE_STRING) ($(subdir))'
if ENABLE_OPENMP
AM_TESTS_ENVIRONMENT = OMP_NUM_THREADS=$${OMP_NUM_THREADS-1}; export OMP_NUM_THREADS;
endif

TEST_EXTENSIONS = .x .sh

# Build test programs:
check_PROGRAMS = $(test_PROGRAMS_) $(xfail_test_PROGRAMS_)

test_SCRIPTS_ = \
    test_couple_config_component.sh \
    test_couple_config_couple.sh \
    test_couple_config_config_output.sh \
    test_couple_config_field.sh \
    test_couple_config_grid.sh \
    test_couple_config_field_couple.sh \
    test_couple_config.sh

# Build programs associated with test scripts:

if TEST_MPI
check_PROGRAMS += \
    test_couple_config_component.x \
    test_couple_config_couple.x \
    test_couple_config_config_output.x \
    test_couple_config_field.x \
    test_couple_config_field_couple.x \
    test_couple_config_grid.x \
    test_couple_config.x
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
test_couple_config_grid.log: test_couple_config_field_couple.log
test_couple_config_field_couple.log: test_couple_config_field.log
test_couple_config_field.log: test_couple_config_couple.log
test_couple_config_couple.log: test_couple_config_config_output.log
test_couple_config_config_output.log: test_couple_config_component.log
test_couple_config_component.log: test_couple_config.log
endif !ENABLE_CONCURRENT_MPI_TESTS
endif TEST_MPI

AM_CPPFLAGS = \
    -I$(top_srcdir)/src/mci \
    -I$(top_srcdir)/src/core \
    -I$(top_srcdir)/src/utils \
    -I$(top_srcdir)/tests/common \
    -I$(top_builddir)/src/core

AM_CFLAGS = \
    $(OPENMP_CFLAGS) \
    $(MPI_CFLAGS) \
    $(YAXT_CFLAGS) \
    $(NETCDF_CFLAGS) \
    $(FYAML_CFLAGS) \
    $(MTIME_CFLAGS)

LDADD_COMMON = \
    $(top_builddir)/tests/common/libtest.a \
    $(top_builddir)/src/mci/libyac_mci.a \
    $(top_builddir)/src/pak/libyac_pak.a \
    $(top_builddir)/src/core/libyac_core.a \
    $(LAPACK_CLIBS) \
    $(MTIME_CLIBS) \
    $(FYAML_CLIBS) \
    $(NETCDF_CLIBS)

LDADD = $(LDADD_COMMON) $(YAXT_CLIBS) $(MPI_CLIBS) $(RPATH_CFLAGS)
