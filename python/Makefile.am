AM_TESTS_ENVIRONMENT = $(SHLIB_ENVIRONMENT)

all-local: python-bindings

.PHONY: python-bindings
python-bindings: setup.py
	$(AM_V_GEN)$(PYTHON) $< `test -z '$(AM_V_GEN)' && echo '-v' || echo '-q'` build_ext --inplace

pip_install_args = \
  --disable-pip-version-check \
  --no-cache-dir \
  --no-input \
  install \
  --ignore-installed \
  --no-build-isolation \
  --no-deps \
  --no-index \
  --no-warn-script-location

install-exec-local:
	$(PYTHON) -m pip $(pip_install_args) . --prefix='$(DESTDIR)$(prefix)'

mostlyclean-local:
	-rm -f yac.c

clean-local:
	-rm -f examples/ex0_simple_reg2d/*.png
	-rm -f examples/ex1_read_structured_netcdf/*.png
	-rm -f examples/ex2_read_unstructured_netcdf/*.png
	-rm -rf build yac.egg-info yac*.so

TEST_EXTENSIONS = .sh

TESTS = examples/ex0_simple_reg2d/run.sh             \
        examples/ex1_read_structured_netcdf/run.sh   \
        examples/ex2_read_unstructured_netcdf/run.sh

if !ENABLE_CONCURRENT_MPI_TESTS
# Run MPI tests ony by one:
examples/ex1_read_structured_netcdf/run.log: examples/ex0_simple_reg2d/run.log
examples/ex2_read_unstructured_netcdf/run.log: examples/ex1_read_structured_netcdf/run.log
endif
