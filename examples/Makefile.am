noinst_PROGRAMS =			\
	ICON2vtk.x			\
	ICON_toy_reg2d.x		\
	ICON_toy_unstruct.x		\
	ICON_toy_unstruct_2.x		\
	task_list.x			\
	config_xml_example.x		\
	explore_patch_recovery.x

AM_CFLAGS = $(XML2_C_INCLUDE) $(NETCDF_C_INCLUDE) -I$(srcdir)/../src -I$(srcdir)/../contrib  -I$(srcdir)/../tests -I$(srcdir)/../src/xml

if USE_MPI
AM_CFLAGS += -DUSE_MPI  $(MPI_C_INCLUDE)
endif

if USE_C_NETCDF
AM_CFLAGS += $(FPP_DEFOPT)USE_C_NETCDF
endif

LDADD = ../src/libyac.a $(XML2_C_LIB) -lm

ICON2vtk_x_LDADD = ../contrib/libgridio.a $(LDADD) $(NETCDF_C_LIB)

ICON_toy_reg2d_x_LDADD = ../contrib/libgridio.a $(LDADD) $(MPI_C_LIB) $(NETCDF_C_LIB)

ICON_toy_unstruct_x_LDADD = ../contrib/libgridio.a $(LDADD) $(MPI_C_LIB) $(NETCDF_C_LIB)

ICON_toy_unstruct_2_x_LDADD = ../contrib/libgridio.a $(LDADD) $(MPI_C_LIB) $(NETCDF_C_LIB)

task_list_x_LDADD = $(LDADD) $(MPI_C_LIB)

explore_patch_recovery_x_LDADD = $(LDADD) $(LAPACK_C_LIB)

ICON2vtk_x_SOURCES = ICON2vtk.c

ICON_toy_reg2d_x_SOURCES = ICON_toy_reg2d.c

ICON_toy_unstruct_x_SOURCES = ICON_toy_unstruct.c

ICON_toy_unstruct_2_x_SOURCES = ICON_toy_unstruct_2.c

task_list_x_SOURCES = task_list.c

config_xml_example_x_SOURCES = config_xml_example.c

explore_patch_recovery_x_SOURCES = explore_patch_recovery.c
