# Copyright (c) 2025 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

FROM debian:bookworm-slim
LABEL maintainer="Nils-Arne Dreier <dreier@dkrz.de>"

RUN DEBIAN_FRONTEND=noninteractive \
    apt-get -qq update \
  && DEBIAN_FRONTEND=noninteractive \
    apt-get -qq install \
    --no-install-recommends \
    curl \
    gcc \
    gfortran \
    libfyaml-dev \
    liblapack-dev \
    libnetcdf-dev \
    libopenmpi-dev \
    make \
    python3-dev \
    python3-isodate \
    python3-matplotlib \
    python3-mpi4py \
    python3-netcdf4 \
    python3-pip \
    python3-scipy \
 && rm -rf /var/lib/apt/lists/*

RUN PIP_BREAK_SYSTEM_PACKAGES=true \
  PIP_ROOT_USER_ACTION=ignore \
  python3 -mpip --no-cache-dir install \
  cython \
  uxarray

# Enable the oversubscription when running mpiexec from OpenMPI, as well as
# running the command as the root user:
ENV \
  OMPI_MCA_rmaps_base_oversubscribe=1 \
  OMPI_ALLOW_RUN_AS_ROOT=1 \
  OMPI_ALLOW_RUN_AS_ROOT_CONFIRM=1

# install yaxt
ARG YAXT_TAG
RUN mkdir -p yaxt-src && cd yaxt-src \
  && curl -sL https://gitlab.dkrz.de/dkrz-sw/yaxt/-/archive/$YAXT_TAG/yaxt-$YAXT_TAG.tar.gz | tar xz --strip-components=1 \
  && ./configure \
        --disable-maintainer-mode \
        --disable-static \
        --with-on-demand-check-programs \
        --without-example-programs \
        --without-perf-programs \
        --without-regard-for-quality \
  && make -j8 install \
  && cd .. && rm -rf yaxt-src \
  && ldconfig

# create user "dwd"
RUN useradd -ms /bin/bash ci

USER ci

WORKDIR /home/ci
ENV HOME=/home/ci

RUN mkdir /home/ci/.local \
    && echo "set nocompatible" >> .exrc
