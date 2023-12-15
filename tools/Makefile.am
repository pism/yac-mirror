if !ENABLE_LIB_ONLY
if !ENABLE_LIB_CORE_ONLY

if HAVE_NETCDF
noinst_PROGRAMS = weights2vtk.x
endif

endif
endif

AM_CFLAGS = \
        -I$(top_srcdir)/contrib \
        -I$(top_srcdir)/src \
        -I$(top_srcdir)/src/core \
        $(MPI_CFLAGS) \
        $(YAXT_CFLAGS) \
        $(NETCDF_CFLAGS)
weights2vtk_x_LDADD = \
        $(top_builddir)/contrib/libyac_utils.a \
        $(top_builddir)/src/mci/libyac_mci.a \
        $(top_builddir)/src/core/libyac_core.a \
        $(NETCDF_CLIBS) \
        $(MPI_CLIBS) \
        $(YAXT_CLIBS)

clean-local:
	-rm -rf *.x.dSYM
