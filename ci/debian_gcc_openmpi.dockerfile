# Copyright (c) 2025 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

FROM debian:bookworm-slim
LABEL maintainer="dreier@dkrz.de"

#Remove some warnings
ENV DEBIAN_FRONTEND=noninteractive


RUN apt-get update \
    && apt-get install -y --no-install-recommends \
    make \
    gcc \
    gfortran \
    libopenmpi-dev \
    openmpi-bin \
    libnetcdff-dev \
    liblapack-dev \
    python3 \
    python3-dev \
    python3-pip \
    python3-mpi4py \
    python3-netcdf4 \
    python3-matplotlib \
    python3-scipy \
    python3-isodate \
    libfyaml-dev \
    curl \
    && apt-get clean \
    && rm -rf /var/lib/apt/lists/* /tmp/* /var/tmp/*

RUN pip install --break-system-packages uxarray cython

# install yaxt
RUN curl -s -L https://gitlab.dkrz.de/dkrz-sw/yaxt/-/archive/release-0.11.3/yaxt-release-0.11.3.tar.gz | \
    tar xvz && \
    cd yaxt-release-0.11.3 && \
    ./configure --without-regard-for-quality --without-example-programs --without-perf-programs --with-pic && \
    make -j 4 && \
    make install

RUN ldconfig

# create user "dwd"
RUN useradd -ms /bin/bash ci

USER ci

WORKDIR /home/ci
ENV HOME=/home/ci

# fixes some warning in openmpi. See https://github.com/open-mpi/ompi/issues/4948
ENV OMPI_MCA_btl_vader_single_copy_mechanism=none
ENV OMPI_MCA_rmaps_base_oversubscribe=true

RUN mkdir /home/ci/.local \
    && echo "set nocompatible" >> .exrc
