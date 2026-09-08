#!/usr/bin/env python3

# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

# The other tests reach yac.utils only through yac.examples, whose __init__
# swallows the import error, and they skip whenever matplotlib or mpi4py is
# missing. A packaging regression in the subpackage would go unnoticed.

from yac.utils import read_grid

assert callable(read_grid)
