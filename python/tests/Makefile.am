generated_scripts = \
    multithreading.py \
    par_nc2plot_test.py \
    par_noise2nc_test.py \
    par_plot_noise_test.py \
    seq_nc2plot_test.py \
    seq_noise2nc_test.py \
    seq_plot_noise_test.py

clean-local:
	-rm -f $(generated_scripts)
	-rm -f *.nc
	-rm -rf noise_0

TEST_EXTENSIONS = .sh

EXTRA_DIST = \
    test_interface.py

TESTS = \
    test_interface.sh \
    test_multithreading.sh \
    test_nc2plot.sh \
    test_nc2plot_parallel.sh \
    test_noise2nc.sh \
    test_noise2nc_parallel.sh \
    test_noise2plot.sh \
    test_noise2plot_parallel.sh

test_nc2plot.log: test_noise2nc.log
if TEST_MPI
test_nc2plot_parallel.log: test_noise2nc_parallel.log
if !ENABLE_CONCURRENT_MPI_TESTS
# Run MPI tests one by one:
test_interface.log: test_noise2plot_parallel.log
test_noise2plot_parallel.log: test_nc2plot_parallel.log
test_noise2nc_parallel.log: test_multithreading.log
endif
endif
