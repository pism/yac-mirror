noinst_PROGRAMS =       \
	ICON2vtk.x            \
	ICON_toy_reg2d.x      \
	ICON_toy_unstruct.x   \
	ICON_toy_unstruct_2.x \
	ICON_toy_cube.x       \
	OASIS3_MCT_example.x  \
	toy_reg2d_atm.x       \
	toy_reg2d_ocn.x       \
	toy_woa_ocn.x         \
	toy_icon_ocn.x        \
	toy_icon_atm.x        \
	toy_icon_runoff_ocn.x \
	toy_icon_runoff_atm.x \
	toy_mpiom_ocn.x       \
	config_xml_example.x  \
	explore_patch_recovery.x \
	perf_toy_icon.x       \
	perf_toy_cube.x       \
	yac_ioserver.x

AM_CFLAGS = $(XML2_C_INCLUDE) $(NETCDF_C_INCLUDE) -I$(srcdir)/../src -I$(srcdir)/../contrib  -I$(srcdir)/../tests -I$(srcdir)/../src/xml -I$(srcdir)/../mtime/include
AM_FCFLAGS = -I../src

if USE_MPI
AM_CFLAGS += -DUSE_MPI  $(MPI_C_INCLUDE)
AM_FCFLAGS +=  $(MPI_FC_INCLUDE) $(FPP_DEFOPT)USE_MPI

noinst_PROGRAMS +=     \
	dummy_atmosphere.x   \
	dummy_atmosphere_c.x \
	dummy_io.x           \
	dummy_io_c.x         \
	dummy_ocean.x        \
	dummy_ocean_c.x      \
	toy_coupling.x
endif

# sources of conditionally compiled programs must be added here to
# ensure that they go into distribution archives
EXTRA_DIST=             \
	dummy_atmosphere.F90  \
	dummy_atmosphere_c.c  \
	dummy_io.F90          \
	dummy_io_c.c          \
	dummy_ocean.F90       \
	dummy_ocean_c.c       \
	toy_coupling.c        \
	toy_common.h

LDADD = ../src/libyac.a ../mtime/libmtime.a $(XML2_C_LIB) -lm $(LAPACK_C_LIB) $(NETCDF_C_LIB)

ICON2vtk_x_LDADD = ../contrib/libgridio.a $(LDADD) $(MPI_C_LIB)

ICON_toy_reg2d_x_LDADD = ../contrib/libgridio.a $(LDADD) $(MPI_C_LIB)

ICON_toy_unstruct_x_LDADD = ../contrib/libgridio.a $(LDADD) $(MPI_C_LIB)

ICON_toy_unstruct_2_x_LDADD = ../contrib/libgridio.a $(LDADD) $(MPI_C_LIB)

OASIS3_MCT_example_x_LDADD = ../contrib/libgridio.a $(LDADD) $(MPI_C_LIB)

ICON_toy_cube_x_LDADD = ../contrib/libgridio.a $(LDADD) $(MPI_C_LIB)

perf_toy_icon_x_LDADD = ../contrib/libgridio.a $(LDADD) $(MPI_C_LIB)

perf_toy_cube_x_LDADD = ../contrib/libgridio.a $(LDADD) $(MPI_C_LIB)

toy_reg2d_atm_x_LDADD = ../contrib/libgridio.a $(LDADD) $(MPI_C_LIB)

toy_reg2d_ocn_x_LDADD = ../contrib/libgridio.a $(LDADD) $(MPI_C_LIB)

toy_icon_atm_x_LDADD = ../contrib/libgridio.a $(LDADD) $(MPI_C_LIB)

toy_icon_ocn_x_LDADD = ../contrib/libgridio.a $(LDADD) $(MPI_C_LIB)

toy_icon_runoff_atm_x_LDADD = ../contrib/libgridio.a $(LDADD) $(MPI_C_LIB)

toy_icon_runoff_ocn_x_LDADD = ../contrib/libgridio.a $(LDADD) $(MPI_C_LIB)

toy_woa_ocn_x_LDADD = ../contrib/libgridio.a $(LDADD) $(MPI_C_LIB)

toy_mpiom_ocn_x_LDADD = ../contrib/libgridio.a $(LDADD) $(MPI_C_LIB)

toy_coupling_x_LDADD = ../contrib/libgridio.a $(LDADD) $(MPI_C_LIB)

dummy_atmosphere_x_LDADD = $(LDADD) $(MPI_FC_LIB)

dummy_io_x_LDADD = $(LDADD) $(MPI_FC_LIB)

dummy_ocean_x_LDADD = $(LDADD) $(MPI_FC_LIB)

dummy_atmosphere_c_x_LDADD = $(LDADD) $(MPI_C_LIB)

dummy_io_c_x_LDADD = $(LDADD) $(MPI_C_LIB)

dummy_ocean_c_x_LDADD = $(LDADD) $(MPI_C_LIB)

yac_ioserver_x_LDADD = $(LDADD) $(MPI_C_LIB)

explore_patch_recovery_x_LDADD = $(LDADD)

ICON2vtk_x_SOURCES = ICON2vtk.c

ICON_toy_reg2d_x_SOURCES = ICON_toy_reg2d.c

ICON_toy_unstruct_x_SOURCES = ICON_toy_unstruct.c

ICON_toy_unstruct_2_x_SOURCES = ICON_toy_unstruct_2.c

ICON_toy_cube_x_SOURCES = ICON_toy_cube.c

OASIS3_MCT_example_x_SOURCES = OASIS3_MCT_example.c

perf_toy_icon_x_SOURCES = perf_toy_icon.c

perf_toy_cube_x_SOURCES = perf_toy_cube.c

toy_reg2d_atm_x_SOURCES = toy_reg2d_atm.c toy_common.c

toy_reg2d_ocn_x_SOURCES = toy_reg2d_ocn.c toy_common.c

toy_icon_atm_x_SOURCES = toy_icon_atm.c

toy_icon_ocn_x_SOURCES = toy_icon_ocn.c

toy_icon_runoff_atm_x_SOURCES = toy_icon_runoff_atm.c

toy_icon_runoff_ocn_x_SOURCES = toy_icon_runoff_ocn.c

toy_woa_ocn_x_SOURCES = toy_woa_ocn.c toy_common.c

toy_mpiom_ocn_x_SOURCES = toy_mpiom_ocn.c toy_common.c

toy_coupling_x_SOURCES = toy_coupling.c

dummy_atmosphere_x_SOURCES = dummy_atmosphere.F90

dummy_ocean_x_SOURCES = dummy_ocean.F90

dummy_io_x_SOURCES = dummy_io.F90

dummy_atmosphere_c_x_SOURCES = dummy_atmosphere_c.c

dummy_io_c_x_SOURCES = dummy_io_c.c

dummy_ocean_c_x_SOURCES = dummy_ocean_c.c

config_xml_example_x_SOURCES = config_xml_example.c

explore_patch_recovery_x_SOURCES = explore_patch_recovery.c

yac_ioserver_x_SOURCES = yac_ioserver.c

