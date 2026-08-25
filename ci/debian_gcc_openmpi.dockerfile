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
    autoconf \
    automake \
    bc \
    ca-certificates \
    cmake \
    curl \
    file \
    gcc \
    gfortran \
    git \
    libfyaml-dev \
    liblapack-dev \
    libnetcdf-dev \
    libopenmpi-dev \
    make \
    pkg-config \
    python3-dev \
    python3-venv \
    ninja-build \
 && rm -rf /var/lib/apt/lists/*

RUN python3 -mvenv /opt/ci/python \
 && PIP_ROOT_USER_ACTION=ignore \
    /opt/ci/python/bin/python3 -mpip --verbose --no-cache-dir install --upgrade pip \
 && PIP_ROOT_USER_ACTION=ignore \
    /opt/ci/python/bin/python3 -mpip --verbose --no-cache-dir install \
    cython \
    isodate \
    matplotlib \
    mpi4py \
    netCDF4 \
    numpy \
    scipy \
    setuptools \
    uxarray \
    wheel
ENV PATH="/opt/ci/python/bin:$PATH"

# Export several OpenMPI environment variables to:
#   - enable the oversubscription when running mpiexec:
ENV OMPI_MCA_rmaps_base_oversubscribe=1
#   - enable running mpiexec as root:
ENV OMPI_ALLOW_RUN_AS_ROOT=1 OMPI_ALLOW_RUN_AS_ROOT_CONFIRM=1
#   - speed up MPI jobs with many ranks:
ENV OMPI_MCA_mpi_yield_when_idle=1

ARG YAXT_TAG
RUN mkdir -p yaxt-src && cd yaxt-src \
 && curl -sSfL --retry 5 --retry-delay 10 --retry-connrefused -o archive.tar.gz https://gitlab.dkrz.de/dkrz-sw/yaxt/-/archive/$YAXT_TAG/yaxt-$YAXT_TAG.tar.gz \
 && tar xz --strip-components=1 -f archive.tar.gz && rm -f archive.tar.gz \
 && ./configure \
    --disable-maintainer-mode \
    --disable-static \
    --prefix=/opt/ci/yaxt \
    --with-on-demand-check-programs \
    --without-example-programs \
    --without-perf-programs \
 && make -j8 install \
 && cd .. && rm -rf yaxt-src
