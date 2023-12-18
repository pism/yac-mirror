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
    multithreading.sh \
    par_nc2plot_test.sh \
    par_noise2nc_test.sh \
    par_plot_noise_test.sh \
    seq_nc2plot_test.sh \
    seq_noise2nc_test.sh \
    seq_plot_noise_test.sh \
    test_interface.sh

seq_nc2plot_test.log: seq_noise2nc_test.log
if TEST_MPI
par_nc2plot_test.log: par_noise2nc_test.log
if !ENABLE_CONCURRENT_MPI_TESTS
# Run MPI tests one by one:
test_interface.log: par_plot_noise_test.log
par_plot_noise_test.log: par_nc2plot_test.log
par_noise2nc_test.log: multithreading.log
endif
endif
