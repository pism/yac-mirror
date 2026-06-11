AM_TESTSUITE_SUMMARY_HEADER = ' for $(PACKAGE_STRING) ($(subdir))'
if ENABLE_OPENMP
AM_TESTS_ENVIRONMENT = OMP_NUM_THREADS=$${OMP_NUM_THREADS-1}; export OMP_NUM_THREADS;
endif

TEST_EXTENSIONS = .x .sh

test_PROGRAMS_ =

# Build test programs:
check_PROGRAMS = $(test_PROGRAMS_) $(xfail_test_PROGRAMS_)

test_SCRIPTS_ = \
    test_interp_method_avg_parallel.sh \
    test_interp_method_callback_parallel.sh \
    test_interp_method_conserv_parallel.sh \
    test_interp_method_creep_parallel.sh \
    test_interp_method_dnn_parallel.sh \
    test_interp_method_file_parallel.sh \
    test_interp_method_fixed_parallel.sh \
    test_interp_method_hcsbb_parallel.sh \
    test_interp_method_ncc_parallel.sh \
    test_interp_method_nnn_parallel.sh \
    test_interp_method_parallel.sh \
    test_interp_method_rbf_parallel.sh \
    test_interp_method_spmap_parallel.sh \
    test_interp_method_config.sh \
    test_interp_method_config_invalid_name.sh \
    test_interp_method_config_param_invalid.sh

xfail_test_SCRIPTS_ =

if TEST_MPI

check_PROGRAMS += \
    test_interp_method_avg_parallel.x \
    test_interp_method_callback_parallel.x \
    test_interp_method_creep_parallel.x \
    test_interp_method_fixed_parallel.x \
    test_interp_method_dnn_parallel.x \
    test_interp_method_hcsbb_parallel.x \
    test_interp_method_ncc_parallel.x \
    test_interp_method_nnn_parallel.x \
    test_interp_method_rbf_parallel.x \
    test_interp_method_conserv_parallel.x \
    test_interp_method_config_invalid_name.x \
    test_interp_method_config_param_invalid.x \
    test_interp_method_config.x

if HAVE_NETCDF

check_PROGRAMS += \
    test_interp_method_file_parallel.x \
    test_interp_method_spmap_parallel.x \
    test_interp_method_parallel.x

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
test_interp_method_spmap_parallel.log: test_interp_method_rbf_parallel.log
test_interp_method_rbf_parallel.log: test_interp_method_parallel.log
test_interp_method_parallel.log: test_interp_method_nnn_parallel.log
test_interp_method_nnn_parallel.log: test_interp_method_ncc_parallel.log
test_interp_method_ncc_parallel.log: test_interp_method_hcsbb_parallel.log
test_interp_method_hcsbb_parallel.log: test_interp_method_fixed_parallel.log
test_interp_method_fixed_parallel.log: test_interp_method_file_parallel.log
test_interp_method_file_parallel.log: test_interp_method_dnn_parallel.log
test_interp_method_dnn_parallel.log: test_interp_method_creep_parallel.log
test_interp_method_creep_parallel.log: test_interp_method_conserv_parallel.log
test_interp_method_conserv_parallel.log: test_interp_method_config_param_invalid.log
test_interp_method_config_param_invalid.log: test_interp_method_config_invalid_name.log
test_interp_method_config_invalid_name.log: test_interp_method_config.log
test_interp_method_config.log: test_interp_method_callback_parallel.log
test_interp_method_callback_parallel.log: test_interp_method_avg_parallel.log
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

LDADD_COMMON = \
    $(top_builddir)/tests/common/libtest.a \
    $(top_builddir)/src/core/libyac_core.a \
    $(LAPACK_CLIBS) \
    $(NETCDF_CLIBS)

LDADD = $(LDADD_COMMON) $(YAXT_CLIBS) $(MPI_CLIBS) $(RPATH_CFLAGS)

test_interp_method_parallel_x_LDADD = $(top_builddir)/src/utils/libyac_utils.a $(LDADD)
