
SUBDIRS = common

SUBDIRS += core

if !ENABLE_LIB_CORE_ONLY
SUBDIRS += mci
endif

SUBDIRS += contrib

if !ENABLE_LIB_CORE_ONLY
if !ENABLE_LIB_ONLY
SUBDIRS += tools
endif
endif
