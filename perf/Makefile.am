noinst_PROGRAMS =                \
        perf_test_cell_search.x  \
        perf_test_bisection.x    \
        perf_test_point_search.x

AM_DEFAULT_SOURCE_EXT = .c
AM_CPPFLAGS = -I$(top_srcdir)/src
LDADD = ../src/libyac.a $(LIBM)

clean-local:
	-rm -rf *.x.dSYM
