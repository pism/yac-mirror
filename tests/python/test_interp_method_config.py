#!/usr/bin/env python3

# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

##
# @file test_interp_method_config.py
# @test
# Tests for the Python InterpMethodConfig user-oriented parameter API.

try:
    from mpi4py import MPI
    comm = MPI.COMM_WORLD
except ImportError:
    comm = None

import math

from yac.core import InterpMethodConfig, InterpolationStack

# Test set/get int (nnn.n)
cfg = InterpMethodConfig("nnn")
cfg.set_param_int("n", 8)
n = cfg.get_param_int("n")
assert n == 8, f"set/get int: expected n==8, got {n}"

# Test set/get double (nnn.max_search_distance)
cfg2 = InterpMethodConfig("nnn")
cfg2.set_param_dble("max_search_distance", 0.5)
d = cfg2.get_param_dble("max_search_distance")
assert d == 0.5, f"set/get dble: expected 0.5, got {d}"

# Test set/get string (nnn.weighted)
cfg3 = InterpMethodConfig("nnn")
cfg3.set_param_str("weighted", "gauss_weighted")
s = cfg3.get_param_str("weighted")
assert s == "gauss_weighted", f"set/get str: expected 'gauss_weighted', got '{s}'"

# Test dot-separated path (dnn.search_distance.fixed)
cfg4 = InterpMethodConfig("dnn")
cfg4.set_param_dble("search_distance.fixed", math.pi / 180.0)
d4 = cfg4.get_param_dble("search_distance.fixed")
assert abs(d4 - math.pi / 180.0) < 1e-15, f"dot-path dble: wrong value {d4}"

# Test add_from_config integrates with InterpolationStack
stack = InterpolationStack()
cfg5 = InterpMethodConfig("nnn")
cfg5.set_param_int("n", 3)
stack.add_from_config(cfg5)

# Test constructing multiple method types with default parameters
for method_name in ("average", "ncc", "dnn", "nnn", "conservative",
                    "fixed", "check", "bernstein_bezier", "creep",
                    "source_to_target_map"):
    c = InterpMethodConfig(method_name)
    assert c is not None, f"failed to create default config for '{method_name}'"
