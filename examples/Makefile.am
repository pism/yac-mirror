noinst_PROGRAMS =              \
        OASIS3_MCT_example.x   \
        dummy_atmosphere.x     \
        dummy_atmosphere_c.x   \
        dummy_io.x             \
        dummy_io_c.x           \
        dummy_ocean.x          \
        dummy_ocean_c.x        \
        perf_toy_cube.x        \
        perf_toy_icon.x        \
        toy_coupling.x         \
        toy_icon_atm.x         \
        toy_icon_ocn.x         \
        toy_icon_runoff_atm.x  \
        toy_icon_runoff_ocn.x  \
        toy_mpiom_ocn.x        \
        toy_multi_cube.x       \
        toy_multi_reg2d.x      \
        toy_multi_unstruct.x   \
        toy_multi_unstruct_2.x \
        toy_reg2d_atm.x        \
        toy_reg2d_ocn.x        \
        toy_woa_ocn.x          \
        yac_ioserver.x

AM_CFLAGS = -I$(top_srcdir)/src $(MPI_CFLAGS)
AM_FCFLAGS = $(FCMODINC)$(top_builddir)/src $(FCPPINC)$(top_builddir)/src $(MPI_FCFLAGS)

LDADD_COMMON = $(top_builddir)/src/libyac.a $(LAPACK_CLIBS) $(MTIME_CLIBS) $(XML2_CLIBS) $(NETCDF_CLIBS)
LDADD = $(LDADD_COMMON) $(MPI_CLIBS)

AM_DEFAULT_SOURCE_EXT = .c
EXTRA_DIST = test_function.h toy_common.h

OASIS3_MCT_example_x_CFLAGS = -I$(top_srcdir)/src -I$(top_srcdir)/contrib $(MTIME_CFLAGS) $(MPI_CFLAGS)
OASIS3_MCT_example_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)

dummy_atmosphere_x_LDADD = $(LDADD_COMMON) $(MPI_FCLIBS)
dummy_atmosphere_x_SOURCES = dummy_atmosphere.f90

dummy_io_x_LDADD = $(LDADD_COMMON) $(MPI_FCLIBS)
dummy_io_x_SOURCES = dummy_io.f90

dummy_ocean_x_LDADD = $(LDADD_COMMON) $(MPI_FCLIBS)
dummy_ocean_x_SOURCES = dummy_ocean.f90

perf_toy_cube_x_CFLAGS = -I$(top_srcdir)/src -I$(top_srcdir)/contrib $(XML2_CFLAGS) $(MPI_CFLAGS)
perf_toy_cube_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)

perf_toy_icon_x_CFLAGS = -I$(top_srcdir)/src -I$(top_srcdir)/contrib $(XML2_CFLAGS) $(MPI_CFLAGS)
perf_toy_icon_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)

toy_coupling_x_CFLAGS = -I$(top_srcdir)/src -I$(top_srcdir)/contrib $(MPI_CFLAGS)
toy_coupling_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)

toy_icon_atm_x_CFLAGS = -I$(top_srcdir)/src -I$(top_srcdir)/contrib $(XML2_CFLAGS) $(MPI_CFLAGS)
toy_icon_atm_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)

toy_icon_ocn_x_CFLAGS = -I$(top_srcdir)/src -I$(top_srcdir)/contrib $(XML2_CFLAGS) $(MPI_CFLAGS)
toy_icon_ocn_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)

toy_icon_runoff_atm_x_CFLAGS = -I$(top_srcdir)/src -I$(top_srcdir)/contrib $(XML2_CFLAGS) $(MPI_CFLAGS)
toy_icon_runoff_atm_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)

toy_icon_runoff_ocn_x_CFLAGS = -I$(top_srcdir)/src -I$(top_srcdir)/contrib $(XML2_CFLAGS) $(MPI_CFLAGS)
toy_icon_runoff_ocn_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)

toy_mpiom_ocn_x_CFLAGS = -I$(top_srcdir)/src -I$(top_srcdir)/contrib $(XML2_CFLAGS) $(MPI_CFLAGS)
toy_mpiom_ocn_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)

toy_multi_cube_x_CFLAGS = -I$(top_srcdir)/src -I$(top_srcdir)/contrib $(XML2_CFLAGS) $(MPI_CFLAGS)
toy_multi_cube_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)

toy_multi_reg2d_x_CFLAGS = -I$(top_srcdir)/src -I$(top_srcdir)/contrib $(XML2_CFLAGS) $(MPI_CFLAGS)
toy_multi_reg2d_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)

toy_multi_unstruct_2_x_CFLAGS = -I$(top_srcdir)/src -I$(top_srcdir)/contrib $(XML2_CFLAGS) $(MPI_CFLAGS)
toy_multi_unstruct_2_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)

toy_multi_unstruct_x_CFLAGS = -I$(top_srcdir)/src -I$(top_srcdir)/contrib $(XML2_CFLAGS) $(MPI_CFLAGS)
toy_multi_unstruct_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)

toy_reg2d_atm_x_CFLAGS = -I$(top_srcdir)/src -I$(top_srcdir)/contrib $(XML2_CFLAGS) $(MPI_CFLAGS)
toy_reg2d_atm_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)

toy_reg2d_ocn_x_CFLAGS = -I$(top_srcdir)/src -I$(top_srcdir)/contrib $(XML2_CFLAGS) $(MPI_CFLAGS)
toy_reg2d_ocn_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)

toy_woa_ocn_x_CFLAGS = -I$(top_srcdir)/src -I$(top_srcdir)/contrib $(XML2_CFLAGS) $(MPI_CFLAGS)
toy_woa_ocn_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)

yac_ioserver_x_CFLAGS = -I$(top_srcdir)/src -I$(top_srcdir)/contrib $(XML2_CFLAGS) $(MPI_CFLAGS)
yac_ioserver_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)

clean-local:
	-rm -rf *.x.dSYM *.vtk *.0 *.i
