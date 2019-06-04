noinst_PROGRAMS =                \
        perf_test_cell_search.x  \
        perf_test_bisection.x    \
        perf_test_point_search.x

AM_DEFAULT_SOURCE_EXT = .c
AM_CFLAGS = -I$(top_srcdir)/src $(YAXT_CFLAGS)
LDADD = $(top_builddir)/src/libyac.a $(MPI_CLIBS)

clean-local:
	-rm -rf *.x.dSYM
