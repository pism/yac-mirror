# SPDX-FileCopyrightText: Copyright (c) 2025 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

YAC_INSTALL_DIR ?= /home/user/Software/YAC
YAXT_ROOT ?= /home/user/Software/yaxt
FYAML_ROOT ?= /home/user/Software/fyaml

CFLAGS = \
	-std=gnu99 -O0 -g \
	$(shell export PKG_CONFIG_PATH=$(YAC_INSTALL_DIR)/lib/pkgconfig ; pkg-config yac-mci --cflags) \
	$(shell export PKG_CONFIG_PATH=$(YAC_INSTALL_DIR)/lib/pkgconfig ; pkg-config yac-utils --cflags)

LIBS = \
	$(shell export PKG_CONFIG_PATH=$(YAC_INSTALL_DIR)/lib/pkgconfig ; pkg-config yac-mci --libs) \
	$(shell export PKG_CONFIG_PATH=$(YAC_INSTALL_DIR)/lib/pkgconfig ; pkg-config yac-utils --libs)

LDFLAGS = $(CFLAGS) -Wl,-rpath $(YAXT_ROOT)/lib -Wl,-rpath $(FYAML_ROOT)/lib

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
