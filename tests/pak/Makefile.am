AM_TESTSUITE_SUMMARY_HEADER = ' for $(PACKAGE_STRING) ($(subdir))'
if ENABLE_OPENMP
AM_TESTS_ENVIRONMENT = OMP_NUM_THREADS=$${OMP_NUM_THREADS-1}; export OMP_NUM_THREADS;
endif

TEST_EXTENSIONS = .x .sh

test_PROGRAMS_ =

xfail_test_PROGRAMS_ =

# Build test programs:
check_PROGRAMS = $(test_PROGRAMS_) $(xfail_test_PROGRAMS_)

test_SCRIPTS_ = \
    test_yac_pak_basic.sh \
    test_yac_pak_collective_output.sh \
    test_yac_pak_tracing.sh \
    test_yac_pak_mci.sh \
    test_yac_pak_mci_component.sh

xfail_test_SCRIPTS_ =

# Build programs associated with test scripts:
if TEST_MPI

if ENABLE_MCI
check_PROGRAMS += \
    test_yac_pak_mci.x \
    test_yac_pak_mci_component.x
endif ENABLE_MCI

check_PROGRAMS += \
    test_yac_pak_basic.x \
    test_yac_pak_collective_output.x \
    test_yac_pak_tracing.x

endif TEST_MPI

noinst_HEADERS = test_yac_pak_common.h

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
test_yac_pak_collective_output.log: test_yac_pak_tracing.log
test_yac_pak_tracing.log: test_yac_pak_mci_component.log
test_yac_pak_mci_component.log: test_yac_pak_mci.log
test_yac_pak_mci.log: test_yac_pak_basic.log
endif !ENABLE_CONCURRENT_MPI_TESTS
endif TEST_MPI

AM_CPPFLAGS = \
    -I$(top_srcdir)/src/core \
    -I$(top_srcdir)/src/pak \
    -I$(top_srcdir)/src/utils \
    -I$(top_srcdir)/tests/common

AM_CFLAGS = \
    $(OPENMP_CFLAGS) \
    $(MPI_CFLAGS) \
    $(YAXT_CFLAGS) \
    $(NETCDF_CFLAGS)

LDADD_COMMON = \
    $(top_builddir)/tests/common/libtest.a \
    $(top_builddir)/src/utils/libyac_utils.a \
    $(top_builddir)/src/pak/libyac_pak.a \
    $(top_builddir)/src/core/libyac_core.a \
    $(LAPACK_CLIBS) \
    $(NETCDF_CLIBS)

LDADD = $(LDADD_COMMON) $(YAXT_CLIBS) $(MPI_CLIBS) $(RPATH_CFLAGS)

test_yac_pak_mci_x_CPPFLAGS = $(AM_CPPFLAGS) -I$(top_srcdir)/src/mci \
    $(FYAML_CFLAGS) $(MTIME_CFLAGS)
test_yac_pak_mci_x_LDADD = $(top_builddir)/src/mci/libyac_mci.a \
    $(FYAML_CLIBS) $(MTIME_CLIBS) $(LDADD)

test_yac_pak_mci_component_x_CPPFLAGS = $(test_yac_pak_mci_x_CPPFLAGS)
test_yac_pak_mci_component_x_LDADD = $(test_yac_pak_mci_x_LDADD)

test_yac_pak_basic_x_SOURCES = \
    test_yac_pak_basic.c \
    test_yac_pak_common.c
test_yac_pak_collective_output_x_SOURCES = \
    test_yac_pak_collective_output.c \
    test_yac_pak_common.c
test_yac_pak_tracing_x_SOURCES = \
    test_yac_pak_tracing.c \
    test_yac_pak_common.c
test_yac_pak_mci_x_SOURCES = \
    test_yac_pak_mci.c \
    test_yac_pak_common.c
test_yac_pak_mci_component_x_SOURCES = \
    test_yac_pak_mci_component.c \
    test_yac_pak_common.c
