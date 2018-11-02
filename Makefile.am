SUBDIRS = src

if !EXTERNAL_MTIME
SUBDIRS += mtime
endif

SUBDIRS += contrib tests

if !ENABLE_LIB_ONLY
SUBDIRS += examples perf
endif


# dependencies automake does not yet find automatically

ACLOCAL_AMFLAGS=-I m4

