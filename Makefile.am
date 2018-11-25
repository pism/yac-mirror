SUBDIRS = src

if !EXTERNAL_MTIME
SUBDIRS += mtime
endif

if !EXTERNAL_LAPACK
SUBDIRS += clapack
endif

SUBDIRS += contrib

if !ENABLE_LIB_ONLY
SUBDIRS += examples perf
endif

SUBDIRS += tests

EXTRA_DIST = config/checksrc config/checkdoc
