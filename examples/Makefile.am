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

AM_CFLAGS = -I$(top_srcdir)/src $(MPI_C_INCLUDE)
AM_FCFLAGS = $(MPI_FC_INCLUDE)

if MPI_ENABLED
AM_FCFLAGS += $(FPP_DEFOPT)USE_MPI
endif

LDADD_COMMON = $(top_builddir)/src/libyac.a $(LIBM) $(LAPACK_LIB) $(MTIME_C_LIB) $(XML2_C_LIB) $(NETCDF_C_LIB)
LDADD = $(LDADD_COMMON) $(MPI_C_LIB)

AM_DEFAULT_SOURCE_EXT = .c
EXTRA_DIST = test_function.h toy_common.h

OASIS3_MCT_example_x_CFLAGS = -I$(top_srcdir)/src -I$(top_srcdir)/contrib $(MTIME_C_INCLUDE) $(MPI_C_INCLUDE)
OASIS3_MCT_example_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)

dummy_atmosphere_x_LDADD = $(LDADD_COMMON) $(MPI_FC_LIB)
dummy_atmosphere_x_SOURCES = dummy_atmosphere.F90

dummy_io_x_LDADD = $(LDADD_COMMON) $(MPI_FC_LIB)
dummy_io_x_SOURCES = dummy_io.F90

dummy_ocean_x_LDADD = $(LDADD_COMMON) $(MPI_FC_LIB)
dummy_ocean_x_SOURCES = dummy_ocean.F90

perf_toy_cube_x_CFLAGS = -I$(top_srcdir)/src -I$(top_srcdir)/contrib $(XML2_C_INCLUDE) $(MPI_C_INCLUDE)
perf_toy_cube_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)

perf_toy_icon_x_CFLAGS = -I$(top_srcdir)/src -I$(top_srcdir)/contrib $(XML2_C_INCLUDE) $(MPI_C_INCLUDE)
perf_toy_icon_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)

toy_coupling_x_CFLAGS = -I$(top_srcdir)/src -I$(top_srcdir)/contrib $(MPI_C_INCLUDE)
toy_coupling_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)

toy_icon_atm_x_CFLAGS = -I$(top_srcdir)/src -I$(top_srcdir)/contrib $(XML2_C_INCLUDE) $(MPI_C_INCLUDE)
toy_icon_atm_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)

toy_icon_ocn_x_CFLAGS = -I$(top_srcdir)/src -I$(top_srcdir)/contrib $(XML2_C_INCLUDE) $(MPI_C_INCLUDE)
toy_icon_ocn_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)

toy_icon_runoff_atm_x_CFLAGS = -I$(top_srcdir)/src -I$(top_srcdir)/contrib $(XML2_C_INCLUDE) $(MPI_C_INCLUDE)
toy_icon_runoff_atm_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)

toy_icon_runoff_ocn_x_CFLAGS = -I$(top_srcdir)/src -I$(top_srcdir)/contrib $(XML2_C_INCLUDE) $(MPI_C_INCLUDE)
toy_icon_runoff_ocn_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)

toy_mpiom_ocn_x_CFLAGS = -I$(top_srcdir)/src -I$(top_srcdir)/contrib $(XML2_C_INCLUDE) $(MPI_C_INCLUDE)
toy_mpiom_ocn_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)

toy_multi_cube_x_CFLAGS = -I$(top_srcdir)/src -I$(top_srcdir)/contrib $(XML2_C_INCLUDE) $(MPI_C_INCLUDE)
toy_multi_cube_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)

toy_multi_reg2d_x_CFLAGS = -I$(top_srcdir)/src -I$(top_srcdir)/contrib $(XML2_C_INCLUDE) $(MPI_C_INCLUDE)
toy_multi_reg2d_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)

toy_multi_unstruct_2_x_CFLAGS = -I$(top_srcdir)/src -I$(top_srcdir)/contrib $(XML2_C_INCLUDE) $(MPI_C_INCLUDE)
toy_multi_unstruct_2_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)

toy_multi_unstruct_x_CFLAGS = -I$(top_srcdir)/src -I$(top_srcdir)/contrib $(XML2_C_INCLUDE) $(MPI_C_INCLUDE)
toy_multi_unstruct_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)

toy_reg2d_atm_x_CFLAGS = -I$(top_srcdir)/src -I$(top_srcdir)/contrib $(XML2_C_INCLUDE) $(MPI_C_INCLUDE)
toy_reg2d_atm_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)

toy_reg2d_ocn_x_CFLAGS = -I$(top_srcdir)/src -I$(top_srcdir)/contrib $(XML2_C_INCLUDE) $(MPI_C_INCLUDE)
toy_reg2d_ocn_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)

toy_woa_ocn_x_CFLAGS = -I$(top_srcdir)/src -I$(top_srcdir)/contrib $(XML2_C_INCLUDE) $(MPI_C_INCLUDE)
toy_woa_ocn_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)

yac_ioserver_x_CFLAGS = -I$(top_srcdir)/src -I$(top_srcdir)/contrib $(XML2_C_INCLUDE) $(MPI_C_INCLUDE)
yac_ioserver_x_LDADD = $(top_builddir)/contrib/libgridio.a $(LDADD)

distclean-local:
	-rm -f *.xml *.xsd *.csv *.txt

clean-local:
	-rm -rf *.x.dSYM *.vtk *.0 *.i
