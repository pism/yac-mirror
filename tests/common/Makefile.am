check_LIBRARIES = libtest.a

noinst_LIBRARIES = libtest.a

libtest_a_SOURCES = \
        dist_grid_utils.c \
        dist_grid_utils.h \
        test_common.c \
        test_common.h \
        test_macros.inc \
        tests.c \
        tests.h \
        utest.F90

if HAVE_NETCDF
libtest_a_SOURCES += \
        weight_file_common.c \
        weight_file_common.h
endif

AM_CFLAGS = \
        -I$(top_srcdir)/src/core \
        $(YAXT_CFLAGS) \
        $(NETCDF_CFLAGS)

if FCMODUC
utest_mod = UTEST.$(FCMODEXT)
else
utest_mod = utest.$(FCMODEXT)
endif

EXTRA_DIST = utest.F90 test_macros.inc
utest_FCDEPS = $(utest_mod) test_macros.inc

$(utest_mod): utest.$(OBJEXT)
	@if test ! -f $@; then rm -f $<; $(MAKE) $<; fi

clean-local:
	-rm -rf *.x.dSYM

mostlyclean-local:
	-rm -f *.$(FCMODEXT) i.*.L *.i
	-rm -rf *.x.dSYM
