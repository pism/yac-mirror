AM_TESTSUITE_SUMMARY_HEADER = ' for $(PACKAGE_STRING) ($(subdir))'
if ENABLE_OPENMP
AM_TESTS_ENVIRONMENT = OMP_NUM_THREADS=$${OMP_NUM_THREADS-1}; export OMP_NUM_THREADS;
endif

TEST_EXTENSIONS = .sh

TESTS = \
    test_abort.sh \
    test_abort_flush.sh \
    test_action.sh \
    test_coroutines.sh \
    test_exit_status.sh \
    test_interface.sh \
    test_multithreading_python.sh \
    test_nc2plot.sh \
    test_nc2plot_parallel.sh \
    test_noise2nc.sh \
    test_noise2nc_parallel.sh \
    test_noise2plot.sh \
    test_noise2plot_parallel.sh \
    test_raw_exchange.sh \
    test_record_replay.sh \
    test_core.sh \
    test_core_grids.sh \
    test_coupling1.sh \
    test_utils.sh

if TEST_MPI
# Some tests require output files of the others:
test_nc2plot.log: test_noise2nc.log
test_nc2plot_parallel.log: test_noise2nc_parallel.log
if !ENABLE_CONCURRENT_MPI_TESTS
# Run MPI tests one by one:
#   1. Temporarily remove the .sh.in templates of the tests that require output
#      files of the others (see above).
#   2. Temporarily remove the .sh.in templates of the tests that produce output
#      files required by the others (see above).
#   3. Run $(top_srcdir)/config/mpi_test_deps.sh to generate the following
#      dependencies:
test_abort_flush.log: test_abort.log
test_abort.log: test_record_replay.log
test_record_replay.log: test_raw_exchange.log
test_raw_exchange.log: test_noise2plot_parallel.log
test_noise2plot_parallel.log: test_noise2plot.log
test_noise2plot.log: test_multithreading.log
test_multithreading.log: test_interface.log
test_interface.log: test_exit_status.log
test_exit_status.log: test_coupling1.log
test_coupling1.log: test_coroutines.log
test_coroutines.log: test_core_grids.log
test_core_grids.log: test_core.log
test_core.log: test_action.log
#   3. Restore all .sh.in templates that were previously removed.
#   4. Add the following rules that make the respective tests run one by one
#      when the concurrent MPI tests are disabled:
test_noise2nc.log: test_nc2plot_parallel.log
#   5. Add a rule that makes the topologically first test from 3. run after the
#      topologically last test from 1.:
test_core.log: test_nc2plot.log
endif !ENABLE_CONCURRENT_MPI_TESTS
endif TEST_MPI

EXTRA_DIST = \
    test_abort.py \
    test_abort_flush.py \
    test_action.py \
    test_coroutines.py \
    test_interface.py \
    test_raw_exchange.py \
    test_core.py \
    test_core_grids.py \
    test_coupling1.py \
    test_utils.py \
    write_dummy_scrip_grid.py

clean-local:
	-rm -rf *.nc *.plots
