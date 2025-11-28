# SPDX-FileCopyrightText: Copyright (c) 2025 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

YAC_INSTALL_DIR ?= /home/user/Software/YAC
YAXT_ROOT ?= /home/user/Software/yaxt

CFLAGS = \
	-std=gnu99 -O0 -g \
	$(shell export PKG_CONFIG_PATH=$(YAC_INSTALL_DIR)/lib/pkgconfig ; pkg-config yac-core --cflags)

LIBS = \
	$(shell export PKG_CONFIG_PATH=$(YAC_INSTALL_DIR)/lib/pkgconfig ; pkg-config yac-core --libs)

LDFLAGS = $(CFLAGS) -Wl,-rpath $(YAXT_ROOT)/lib

CC = mpicc
LD = mpicc

.PHONY: clean

.SUFFIXES:

all: test_install.x

clean:
	rm -rf *.x *.o *.mod

%.o: %.c
	$(CC) $(CFLAGS) -c $<

test_install.x: test_install.o
	$(LD) $(LDFLAGS) $^ $(LIBS) -o $@
