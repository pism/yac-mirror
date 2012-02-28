noinst_PROGRAMS =							\
	use_case.x							\
	use_case2.x							\
	ICON2vtk.x

AM_CFLAGS = -I$(srcdir)/../src -I$(srcdir)/../contrib

LDADD = ../src/libyac.a -lm

ICON2vtk_x_LDADD = ../contrib/libgridio.a $(LDADD) $(NETCDF_C_LIB)

use_case_x_SOURCES = use_case.c

use_case2_x_SOURCES = use_case2.c

ICON2vtk_x_SOURCES = ICON2vtk.c
