noinst_PROGRAMS =	\
	use_case.x	\
	use_case2.x	\
	ICON2vtk.x      \
	task_list.x
AM_CFLAGS = $(XML2_C_INCLUDE) -I$(srcdir)/../src -I$(srcdir)/../contrib  -I$(srcdir)/../tests -I$(srcdir)/../src/xml

LDADD = ../src/libyac.a $(XML2_C_LIB) -lm

ICON2vtk_x_LDADD = ../contrib/libgridio.a $(LDADD) $(NETCDF_C_LIB)

task_list_x_LDADD = $(LDADD)

use_case_x_SOURCES = use_case.c

use_case2_x_SOURCES = use_case2.c

ICON2vtk_x_SOURCES = ICON2vtk.c

task_list_x_SOURCES = task_list.c

