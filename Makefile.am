SUBDIRS = src grids

if !ENABLE_LIB_CORE_ONLY
if !EXTERNAL_MTIME
SUBDIRS += mtime
endif
endif

if !EXTERNAL_LAPACK
SUBDIRS += clapack
endif

if !ENABLE_LIB_CORE_ONLY
if ENABLE_PYTHON_BINDINGS
SUBDIRS += python
endif
endif

SUBDIRS += contrib

if !ENABLE_LIB_CORE_ONLY
if !ENABLE_LIB_ONLY
SUBDIRS += examples
endif
endif

if !ENABLE_LIB_CORE_ONLY
if !ENABLE_LIB_ONLY
SUBDIRS += tools
endif
endif

SUBDIRS += tests

EXTRA_DIST = config/checksrc config/checkdoc
