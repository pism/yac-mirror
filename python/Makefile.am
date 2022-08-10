AM_TESTS_ENVIRONMENT = $(SHLIB_ENVIRONMENT)

all-local: python-bindings

.PHONY: python-bindings
python-bindings:
	$(AM_V_GEN)$(PYTHON) setup.py `test -z '$(AM_V_GEN)' && echo '-v' || echo '-q'` build_ext --inplace

clean-local:
	-rm -f *.so

TEST_EXTENSIONS = .sh

TESTS = examples/ex0_simple_reg2d/run.sh             \
        examples/ex1_read_structured_netcdf/run.sh   \
        examples/ex2_read_unstructured_netcdf/run.sh

if !ENABLE_CONCURRENT_MPI_TESTS
# Run MPI tests ony by one:
examples/ex1_read_structured_netcdf/run.log: examples/ex0_simple_reg2d/run.log
examples/ex2_read_unstructured_netcdf/run.log: examples/ex1_read_structured_netcdf/run.log
endif
