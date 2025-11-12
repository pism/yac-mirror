#!/bin/bash

# Copyright (c) 2025 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

set -eu

CI_PROJECT_DIR=${CI_PROJECT_DIR:-"$(dirname "$0")/../../.."}

${CI_PROJECT_DIR}/configure \
--disable-utils \
--disable-mpi-checks \
--disable-silent-rules \
--enable-concurrent-mpi-tests \
--disable-openmp \
--enable-python-bindings \
--with-external-mtime \
--with-fyaml-root=$FYAML_ROOT \
--with-mtime-root=$MTIME_ROOT \
--with-netcdf-root=$NETCDF_ROOT \
--with-yaxt-root=$YAXT_ROOT \
MKL_CFLAGS="`pkg-config --cflags mkl-static-lp64-seq`" \
MKL_CLIBS="`pkg-config --libs mkl-static-lp64-seq`" \
"$@"
