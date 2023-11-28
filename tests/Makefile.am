# Copyright (c) 2024 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

SUBDIRS = common

SUBDIRS += core

if !ENABLE_LIB_CORE_ONLY
SUBDIRS += mci
endif

SUBDIRS += contrib

if ENABLE_TOOLS
SUBDIRS += tools
endif
