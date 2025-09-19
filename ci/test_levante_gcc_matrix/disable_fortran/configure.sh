#!/bin/bash

# Copyright (c) 2025 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

set -eu

CI_PROJECT_DIR=${CI_PROJECT_DIR:-"$(dirname "$0")/../../.."}

${CI_PROJECT_DIR}/configure \
--disable-mpi-checks \
--disable-fortran-bindings \
--disable-silent-rules \
--enable-concurrent-mpi-tests \
--enable-netcdf \
--enable-python-bindings \
--with-netcdf-root=$NETCDF_ROOT \
--with-fyaml-root=$FYAML_ROOT \
--with-external-mtime \
--with-mtime-root=$MTIME_ROOT \
--with-yaxt-root=$YAXT_ROOT \
MKL_CFLAGS="`pkg-config --cflags mkl-static-lp64-seq`" \
MKL_CLIBS="`pkg-config --libs mkl-static-lp64-seq`" \
"$@"
