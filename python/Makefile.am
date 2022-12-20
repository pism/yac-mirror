AM_CFLAGS = -I$(top_srcdir)/src $(MPI_CFLAGS)
LDADD = $(top_builddir)/src/libyac.a \
        $(LAPACK_CLIBS) \
        $(MTIME_CLIBS) \
        $(XML2_CLIBS) \
        $(FYAML_CLIBS) \
        $(NETCDF_CLIBS) \
        $(LONG_DOUBLE_CLIBS) \
        $(YAXT_CLIBS) \
        $(MPI_CLIBS)

all-local: python-bindings

setup_env = \
  CC='$(CC)' \
  LDSHARED='' \
  CPPFLAGS='$(CPPFLAGS)' \
  CFLAGS='$(AM_CFLAGS) $(CFLAGS)' \
  LDFLAGS='$(LDFLAGS)' \
  LIBS='$(LDADD) $(LIBS)'

.PHONY: python-bindings
python-bindings: setup.py
	$(AM_V_GEN)$(setup_env) $(PYTHON) $< `test -z '$(AM_V_GEN)' && echo '-v' || echo '-q'` build_ext --inplace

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
	$(setup_env) $(PYTHON) -m pip $(pip_install_args) . --prefix='$(DESTDIR)$(prefix)'

mostlyclean-local:
	-rm -f yac.c

clean-local:
	-rm -f examples/ex0_simple_reg2d/*.png
	-rm -f examples/ex1_read_structured_netcdf/*.png
	-rm -f examples/ex2_read_unstructured_netcdf/*.png
	-rm -rf build yac.egg-info yac*.so

TEST_EXTENSIONS = .sh

# The rest of the files are added automatically because we create symlinks to
# them at the configure time:
EXTRA_DIST = \
        examples/ex0_simple_reg2d/example.py \
        examples/ex1_read_structured_netcdf/netcdf2yac.py \
        examples/ex1_read_structured_netcdf/plot.py \
        examples/ex2_read_unstructured_netcdf/netcdf2yac.py \
        examples/ex2_read_unstructured_netcdf/plot.py

TESTS = \
        examples/ex0_simple_reg2d/run.sh \
        examples/ex1_read_structured_netcdf/run.sh \
        examples/ex2_read_unstructured_netcdf/run.sh

if !ENABLE_CONCURRENT_MPI_TESTS
# Run MPI tests ony by one:
examples/ex1_read_structured_netcdf/run.log: examples/ex0_simple_reg2d/run.log
examples/ex2_read_unstructured_netcdf/run.log: examples/ex1_read_structured_netcdf/run.log
endif

# The test script reside in subdirectories that do not have their own makefiles
# and Automake generates the update rules for them in the root Makefile.
# However, the root Makefile does not know that we need the files for the
# testing and does not update them before running. Therefore, we have to
# duplicate the rules here (with some modifications, see the automatically
# generated rules in $(top_srcdir)/tests/Makefile.in):
examples/ex0_simple_reg2d/run.sh: $(top_builddir)/config.status $(srcdir)/examples/ex0_simple_reg2d/run.sh.in
	cd $(top_builddir) && $(SHELL) ./config.status $(subdir)/$@
examples/ex1_read_structured_netcdf/run.sh: $(top_builddir)/config.status $(srcdir)/examples/ex1_read_structured_netcdf/run.sh.in
	cd $(top_builddir) && $(SHELL) ./config.status $(subdir)/$@
examples/ex2_read_unstructured_netcdf/run.sh: $(top_builddir)/config.status $(srcdir)/examples/ex2_read_unstructured_netcdf/run.sh.in
	cd $(top_builddir) && $(SHELL) ./config.status $(subdir)/$@
