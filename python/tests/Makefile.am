# Copyright (c) 2024 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

TEST_EXTENSIONS = .sh

TESTS = \
    test_interface.sh \
    test_multithreading.sh \
    test_nc2plot.sh \
    test_nc2plot_parallel.sh \
    test_noise2nc.sh \
    test_noise2nc_parallel.sh \
    test_noise2plot.sh \
    test_noise2plot_parallel.sh \
    test_coroutines.sh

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

EXTRA_DIST = \
    test_interface.py \
    test_coroutines.py

clean-local:
	-rm -rf *.nc *.plots
