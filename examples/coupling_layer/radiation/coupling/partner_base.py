# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

"""What a partner-specific coupling module is to the radiation component.

A partner is an object with one method per stage of the coupling's start.
`coupling.Coupling` calls each stage on every partner of the run, in order.
Two points separate the stages: the synchronisation of definitions and the
end of the definition phase. A partner that needs a component of its own
registers it in its constructor. Every stage is abstract, so a partner
implements each one, if only empty. Adding a partner is adding a class and an
entry in `coupling.Partners`. No stage of the basic module has to learn its
name.
"""

from __future__ import annotations

import abc
from dataclasses import dataclass
from datetime import timedelta
from typing import Any, Sequence

from radiation.coupling.coupler_base import Coupler
from radiation.model.grid import Grid


@dataclass(frozen=True)
class Setup:
    """What the model describes about itself at setup, for every partner.

    A partner takes what it needs from it and ignores the rest.
    """

    #: The grid of the model
    grid: Grid
    #: The time step of the model
    timestep: timedelta
    #: What the model offers to be written out: objects with a `name`, a
    #: `units`, a `standard_name` and a `value` taking the radiative fluxes
    #: of a call and returning the array of one variable
    diagnostics: Sequence[Any]


class Partner(abc.ABC):
    """
    A coupling partner of this component. A partner holds the handles of the
    fields it defines.
    """

    def __init__(self, coupler: Coupler):
        self.coupler = coupler

    @abc.abstractmethod
    def define(self, setup: Setup) -> None:
        """Before the synchronisation: definitions that depend on nothing
        defined elsewhere. A partner may synchronise at a moment this
        component cannot know, and then sees them."""

    @abc.abstractmethod
    def define_after_sync(self, setup: Setup) -> None:
        """After the synchronisation: definitions derived from what other
        components defined."""

    @abc.abstractmethod
    def check(self) -> None:
        """After the definition phase: checks that need the role of a field
        or the definitions of another component."""
