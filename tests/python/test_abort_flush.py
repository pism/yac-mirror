#!/usr/bin/env python3

# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

# Prints a line and then aborts from within the C library;
# test_abort_flush.sh checks that the line still reaches the output.
# stdout is switched to block buffering, as it is when writing to a pipe,
# so that the line is still buffered when the abort happens.

import sys
import yac

sys.stdout.reconfigure(line_buffering=False)
print("printed before abort")
yac.YAC().read_config_yaml("missing.yaml")
