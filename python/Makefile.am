if ENABLE_PYTHON_BINDINGS

AM_TESTS_ENVIRONMENT = $(SHLIB_ENVIRONMENT)

all-local:
	$(PYTHON) setup.py build_ext --inplace

clean-local:
	-rm -f *.so

TESTS = examples/ex0_simple_reg2d/run.sh             \
        examples/ex1_read_structured_netcdf/run.sh   \
        examples/ex2_read_unstructured_netcdf/run.sh

endif
