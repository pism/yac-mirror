#!/bin/bash

# Copyright (c) 2025 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

set -eu

CI_PROJECT_DIR=${CI_PROJECT_DIR:-"$(dirname "$0")/../../.."}

${CI_PROJECT_DIR}/configure \
--disable-mpi-checks \
--disable-silent-rules \
--with-yaxt-root=$YAXT_ROOT \
--with-fyaml-root=$FYAML_ROOT \
--prefix=$YAC_INSTALL_DIR \
"$@"
