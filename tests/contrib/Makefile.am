AM_TESTS_ENVIRONMENT = $(SHLIB_ENVIRONMENT_MAKE)

TEST_EXTENSIONS = .x .sh

test_PROGRAMS_ =                                    \
        test_generate_cubed_sphere.x                \
        test_grid2vtk.x                             \
        test_vtk_output.x

xfail_test_PROGRAMS_ =

# Build test programs:
check_PROGRAMS = $(test_PROGRAMS_) $(xfail_test_PROGRAMS_)

test_SCRIPTS_ =                                        \
        test_duplicate_stencils_parallel.sh            \
        test_read_cube_csv.sh                          \
        test_read_fesom.sh                             \
        test_read_icon_parallel.sh                     \
        test_read_icon.sh                              \
        test_read_mpiom.sh                             \
        test_read_scrip.sh                             \
        test_read_scrip_parallel.sh                    \
        test_read_woa_data.sh

xfail_test_SCRIPTS_ =

# Build programs associated with test scripts:
check_PROGRAMS += \
        test_read_cube_csv.x

if TEST_NETCDF
check_PROGRAMS +=                        \
        test_read_fesom.x                \
        test_read_icon.x                 \
        test_read_mpiom.x                \
        test_read_scrip.x                \
        test_read_woa_data.x
endif

if TEST_MPI
check_PROGRAMS +=                             \
        test_duplicate_stencils_parallel.x

if TEST_NETCDF
check_PROGRAMS +=                             \
        test_read_icon_parallel.x             \
        test_read_scrip_parallel.x
endif

endif

TESTS =                         \
        $(test_PROGRAMS_)       \
        $(test_SCRIPTS_)        \
        $(xfail_test_PROGRAMS_) \
        $(xfail_test_SCRIPTS_)

XFAIL_TESTS =                   \
        $(xfail_test_PROGRAMS_) \
        $(xfail_test_SCRIPTS_)

if !ENABLE_CONCURRENT_MPI_TESTS
# Run MPI tests ony by one:
test_read_cube_csv.log: test_duplicate_stencils_parallel.log
test_read_fesom.log: test_read_cube_csv.log
test_read_icon_parallel.log: test_read_fesom.log
test_read_icon.log: test_read_icon_parallel.log
test_read_mpiom.log: test_read_icon.log
test_read_scrip.log: test_read_mpiom.log
test_read_scrip_parallel.log: test_read_scrip.log
test_read_woa_data.log: test_read_scrip_parallel.log
endif

AM_CPPFLAGS = -DVERBOSE
AM_CFLAGS = \
        -I$(top_srcdir)/src/core \
        -I$(top_srcdir)/contrib \
        -I$(top_srcdir)/tests/common \
        $(MPI_CFLAGS) \
        $(YAXT_CFLAGS) \
        $(NETCDF_CFLAGS)

LDADD = \
        $(top_builddir)/contrib/libyac_utils.a \
        $(top_builddir)/tests/common/libtest.a \
        $(top_builddir)/src/core/libyac_core.a \
        $(LAPACK_CLIBS) \
        $(FYAML_CLIBS) \
        $(NETCDF_CLIBS) \
        $(YAXT_CLIBS) \
        $(MPI_CLIBS)

AUTOMAKE_OPTIONS = color-tests

clean-local:
	-rm -rf *.0 *.1 *.2 *.err *.log *.vtk

mostlyclean-local:
	-rm -f *.$(FCMODEXT) i.*.L *.i
	-rm -rf *.x.dSYM
