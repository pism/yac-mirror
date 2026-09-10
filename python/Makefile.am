AM_CPPFLAGS = -DYAC_CYTHON
# Cython-generated C triggers -Wpedantic (function-pointer casts) and, since
# Cython 3.1 merges all string constants into one blob, -Woverlength-strings;
# neither is actionable in generated code (cf. -Wno-pedantic in CMakeLists.txt).
AM_CFLAGS = \
    $(PYTHON_EXT_CFLAGS) \
    $(PIC_CFLAGS) \
    -I$(top_srcdir)/src/mci \
    -I$(top_srcdir)/src/core \
    -I$(top_builddir)/src/core \
    -I$(top_builddir)/src/utils \
    $(YAXT_CFLAGS) \
    $(NETCDF_CFLAGS) \
    $(MPI_CFLAGS) \
    $(PYTHON_CFLAGS)

if ENABLE_MCI
LDADD = \
    $(abs_top_builddir)/src/mci/libyac_mci.a \
    $(abs_top_builddir)/src/pak/libyac_pak.a \
    $(MTIME_CLIBS) \
    $(FYAML_CLIBS)
else
LDADD =
endif

if ENABLE_UTILS
  LDADD += $(abs_top_builddir)/src/utils/libyac_utils.a
endif

LDADD += \
    $(abs_top_builddir)/src/core/libyac_core.a \
    $(OPENMP_CFLAGS) \
    $(LAPACK_CLIBS) \
    $(YAXT_CLIBS) \
    $(MPI_CLIBS) \
    $(RPATH_CFLAGS) \
    $(NETCDF_CLIBS)

# A dummy library just to trigger Automake to inject all required rules:
EXTRA_LIBRARIES = libdummypyyac.a
nodist_libdummypyyac_a_SOURCES = yac_py.c src/core_py.c

all-local: python-bindings

setup_env = \
  CC='$(CC)' \
  LDFLAGS='$(LDFLAGS)' \
  LDADD='$(LDADD)' \
  LIBS='$(LIBS)' \
  YAC_OVERRIDE_PY_BUILD=$${YAC_OVERRIDE_PY_BUILD-yes}

python_sources = src/core_py.$(OBJEXT)

if ENABLE_MCI
python_sources += yac_py.$(OBJEXT)
endif

.PHONY: python-bindings
python-bindings: setup.py ${python_sources}
	@cmd="$(setup_env) $(PYTHON) $< `test -z '$(AM_V_GEN)' && echo '-v' || echo '-q'` build --build-lib $(builddir)"; \
	if test -n '$(AM_V_GEN)'; then \
	  echo "  GEN     " $@; \
	else \
	  echo "$$cmd"; \
	fi; \
	eval "$$cmd"

# src/yac/_yac.py is a Cython "pure Python mode" module; see the note on
# src/core_py.c below.
yac_py.c: src/yac/_yac.py src/yac/_yac.pxd
	@cmd="$(PYTHON) -m cython `test -z '$(AM_V_GEN)' && echo '-v'` -o $@ -3 --cleanup 3 --module-name='yac._yac' -I '$(srcdir)/src' -X embedsignature=True $<"; \
	if test -n '$(AM_V_GEN)'; then \
	  echo "  GEN     " $@; \
	else \
	  echo "$$cmd"; \
	fi; \
	eval "$$cmd"

# src/yac/core.py is a Cython "pure Python mode" module; its C declarations live
# in src/yac/core.pxd, which Cython looks up by the full module name (yac.core).
# Hence the `yac/` directory and the -I on src/.
src/core_py.c: src/yac/core.py src/yac/core.pxd
	@cmd="$(PYTHON) -m cython `test -z '$(AM_V_GEN)' && echo '-v'` -o $@ -3 --cleanup 3 --module-name='yac.core' -I '$(srcdir)/src' -X embedsignature=True $<"; \
	if test -n '$(AM_V_GEN)'; then \
	  echo "  GEN     " $@; \
	else \
	  echo "$$cmd"; \
	fi; \
	eval "$$cmd"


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
	$(setup_env) $(PYTHON) -m pip $(pip_install_args) . --prefix='$(DESTDIR)$(exec_prefix)'

mostlyclean-local:
	-rm -f yac_py.c src/core_py.c

clean-local:
	-rm -rf build yac.egg-info yac

EXTRA_DIST = \
    src/yac/examples/__init__.py \
    src/yac/examples/driver.py \
    src/yac/examples/netcdf_reader.py \
    src/yac/examples/netcdf_writer.py \
    src/yac/examples/noisegenerator.py \
    src/yac/examples/plotter.py \
    src/yac/examples/statistics.py \
    src/yac/utils/__init__.py \
    src/yac/utils/grid_utils.py \
    src/yac/_yac.py \
    src/yac/_yac.pxd \
    src/yac/core.py \
    src/yac/core.pxd
