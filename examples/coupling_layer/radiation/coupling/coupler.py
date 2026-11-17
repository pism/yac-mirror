# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

"""Selects the radiation component's coupler at run time.

The contract is `coupler_base.Coupler`; this module knows the implementations
by the name the command line selects them with and creates the one a run asks
for. Only the module of that implementation is imported, so a run that does
not select YAC never loads it.
"""

from __future__ import annotations

import importlib

from radiation.coupling.coupler_base import Coupler, CouplingError

#: The implementations this component can be run with: name on the command
#: line, module and class
IMPLEMENTATIONS = {
    "yac": ("radiation.coupling.coupler_yac", "CouplerYac"),
    "none": ("radiation.coupling.coupler_none", "CouplerNone"),
}

#: The implementation a run gets unless it asks for another
DEFAULT_NAME = "yac"


def create(coupler_name: str, comp_name: str,
           config_filename: str) -> Coupler:
    """Bring up the coupling library `coupler_name` names, for one component.
    """
    if coupler_name not in IMPLEMENTATIONS:
        raise CouplingError(
            f"[{comp_name}] no coupling library called '{coupler_name}' is "
            "available to this component")
    module_name, class_name = IMPLEMENTATIONS[coupler_name]
    implementation = getattr(importlib.import_module(module_name), class_name)
    return implementation(comp_name, config_filename)
