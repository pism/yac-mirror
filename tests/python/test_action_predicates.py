#!/usr/bin/env python3

# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

##
# @file test_action_predicates.py
# @test
# Tests for the Action enum predicates.

try:
    from mpi4py import MPI
except Exception:
    pass

import yac
from yac import Action

expected = {
    #                        update_only  for_restart  out_of_bound
    Action.NONE:            (True,        False,       False),
    Action.REDUCTION:       (False,       False,       False),
    Action.COUPLING:        (False,       False,       False),
    Action.GET_FOR_RESTART: (False,       True,        False),
    Action.PUT_FOR_RESTART: (False,       True,        False),
    Action.OUT_OF_BOUND:    (True,        False,       True),
}

for action, (uo, fr, ob) in expected.items():
    assert action.update_only == uo, \
        f"update_only wrong for {action.name}: expected {uo}"
    assert action.for_restart == fr, \
        f"for_restart wrong for {action.name}: expected {fr}"
    assert action.out_of_bound == ob, \
        f"out_of_bound wrong for {action.name}: expected {ob}"

# consistency: update_only and for_restart are mutually exclusive;
# out_of_bound implies update_only
for action in Action:
    assert not (action.update_only and action.for_restart), \
        f"update_only and for_restart both true for {action.name}"
    assert not (action.out_of_bound and not action.update_only), \
        f"out_of_bound without update_only for {action.name}"
