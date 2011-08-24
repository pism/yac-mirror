noinst_PROGRAMS =							\
	perf_test_cell_search.x						\
	perf_test_bisection.x                                           \
        perf_test_point_search.x

AM_CFLAGS = -I$(srcdir)/../src

LDADD = ../src/libyac.a -lm

perf_test_cell_search_x_SOURCES = perf_test_cell_search.c

perf_test_bisection_x_SOURCES = perf_test_bisection.c

perf_test_point_search_x_SOURCES = perf_test_point_search.c

