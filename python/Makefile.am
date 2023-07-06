AM_CFLAGS = -I$(top_srcdir)/src $(MPI_CFLAGS)
LDADD = $(top_builddir)/src/libyac.a \
        $(LAPACK_CLIBS) \
        $(MTIME_CLIBS) \
        $(FYAML_CLIBS) \
        $(NETCDF_CLIBS) \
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
	-rm -rf examples/yac_modules/tests/seq_noise
	-rm -rf examples/yac_modules/tests/par_noise
	-rm -rf examples/yac_modules/tests/seq_nc_noise
	-rm -rf examples/yac_modules/tests/par_nc_noise
  -rm -f examples/yac_modules/tests/seq_noise.nc
  -rm -f examples/yac_modules/tests/par_noise.nc
	-rm -rf build yac.egg-info yac*.so

TEST_EXTENSIONS = .sh

EXTRA_DIST = \
        examples/yac_modules/driver.py \
        examples/yac_modules/nc_reader.py \
        examples/yac_modules/nc_writer.py \
        examples/yac_modules/noisegenerator.py \
        examples/yac_modules/plotter.py

TESTS = \
        examples/yac_modules/tests/seq_plot_noise_test.sh \
        examples/yac_modules/tests/par_plot_noise_test.sh \
        examples/yac_modules/tests/seq_noise2nc_test.sh \
        examples/yac_modules/tests/par_noise2nc_test.sh \
        examples/yac_modules/tests/seq_nc2plot_test.sh \
        examples/yac_modules/tests/par_nc2plot_test.sh

examples/yac_modules/tests/seq_nc2plot_test.log: examples/yac_modules/tests/seq_noise2nc_test.log
if !ENABLE_CONCURRENT_MPI_TESTS
# Run MPI tests ony by one:
examples/yac_modules/tests/par_nc2plot_test.log: examples/yac_modules/tests/par_noise2nc_test.log
examples/yac_modules/tests/par_noise2nc_test.log: examples/yac_modules/tests/par_plot_noise_test.log
endif

# The test script reside in subdirectories that do not have their own makefiles
# and Automake generates the update rules for them in the root Makefile.
# However, the root Makefile does not know that we need the files for the
# testing and does not update them before running. Therefore, we have to
# duplicate the rules here (with some modifications, see the automatically
# generated rules in $(top_srcdir)/tests/Makefile.in):
examples/yac_modules/tests/seq_plot_noise_test.sh: $(top_builddir)/config.status $(srcdir)/examples/yac_modules/tests/seq_plot_noise_test.sh.in
	cd $(top_builddir) && $(SHELL) ./config.status $(subdir)/$@
examples/yac_modules/tests/par_plot_noise_test.sh: $(top_builddir)/config.status $(srcdir)/examples/yac_modules/tests/par_plot_noise_test.sh.in
	cd $(top_builddir) && $(SHELL) ./config.status $(subdir)/$@
examples/yac_modules/tests/seq_noise2nc_test.sh: $(top_builddir)/config.status $(srcdir)/examples/yac_modules/tests/seq_noise2nc_test.sh.in
	cd $(top_builddir) && $(SHELL) ./config.status $(subdir)/$@
examples/yac_modules/tests/par_noise2nc_test.sh: $(top_builddir)/config.status $(srcdir)/examples/yac_modules/tests/par_noise2nc_test.sh.in
	cd $(top_builddir) && $(SHELL) ./config.status $(subdir)/$@
examples/yac_modules/tests/seq_nc2plot_test.sh: $(top_builddir)/config.status $(srcdir)/examples/yac_modules/tests/seq_nc2plot_test.sh.in
	cd $(top_builddir) && $(SHELL) ./config.status $(subdir)/$@
examples/yac_modules/tests/par_nc2plot_test.sh: $(top_builddir)/config.status $(srcdir)/examples/yac_modules/tests/par_nc2plot_test.sh.in
	cd $(top_builddir) && $(SHELL) ./config.status $(subdir)/$@
