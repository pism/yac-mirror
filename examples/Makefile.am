noinst_PROGRAMS =	     \
	ICON2vtk.x           \
	task_list.x          \
	config_xml_example.x \
	explore_patch_recovery.x

AM_CFLAGS = $(XML2_C_INCLUDE) $(NETCDF_C_INCLUDE) -I$(srcdir)/../src -I$(srcdir)/../contrib  -I$(srcdir)/../tests -I$(srcdir)/../src/xml

if USE_MPI
AM_CFLAGS += -DUSE_MPI  $(MPI_C_INCLUDE)
endif

LDADD = ../src/libyac.a $(XML2_C_LIB) -lm

ICON2vtk_x_LDADD = ../contrib/libgridio.a ../src/libyac.a -lm $(NETCDF_C_LIB)

task_list_x_LDADD = $(LDADD) $(MPI_C_LIB)

config_xml_example_x_LDADD = $(LDADD)

explore_patch_recovery_x_LDADD = $(LDADD) -llapack

ICON2vtk_x_SOURCES = ICON2vtk.c

task_list_x_SOURCES = task_list.c

config_xml_example_x_SOURCES = config_xml_example.c

explore_patch_recovery_x_SOURCES = explore_patch_recovery.c
