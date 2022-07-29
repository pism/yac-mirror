SUBDIRS = src

if !EXTERNAL_MTIME
SUBDIRS += mtime
endif

if !EXTERNAL_LAPACK
SUBDIRS += clapack
endif

SUBDIRS += contrib

if !ENABLE_LIB_ONLY
SUBDIRS += examples
endif

SUBDIRS += tests

SUBDIRS += python

EXTRA_DIST = config/checksrc config/checkdoc
