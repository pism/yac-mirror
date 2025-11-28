#!/bin/bash

# Copyright (c) 2025 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

set -eu

CI_PROJECT_DIR=${CI_PROJECT_DIR:-"$(dirname "$0")/../../.."}

${CI_PROJECT_DIR}/configure \
--disable-mci \
--disable-utils \
--disable-examples \
--disable-tools \
--disable-mpi-checks \
--disable-silent-rules \
--with-yaxt-root=$YAXT_ROOT \
--prefix=$YAC_INSTALL_DIR \
"$@"
