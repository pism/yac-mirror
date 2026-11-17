# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

"""What the radiation component offers to be written out.

The radiation's second partner, and an optional one: a run has it when the
model is configured to offer its diagnostics, and the radiation computes the
same either way. It is the Python counterpart of
`atmosphere/coupling/coupling_output_mod.F90`.

It names no consumer and no variable. The variables come from the model, each
with its units and standard name. This partner offers every one of them
through a component of its own, `radiation_output`, on the grid of the
radiation. Whoever wants them asks that component and defines the couples
itself; this partner puts only what somebody asked for.

The constructor registers the component before the component of the model
closes the registration of components.
"""

from __future__ import annotations

from radiation.coupling.coupler_base import Coupler
from radiation.coupling.partner_base import Partner, Setup

#: The component every variable is offered through
OUTPUT_COMP_NAME = "radiation_output"


class Output(Partner):
    """Whoever writes out the diagnostics of the radiation."""

    def __init__(self, coupler: Coupler):
        super().__init__(coupler)
        self.coupler.predef_comp(OUTPUT_COMP_NAME)

    def define(self, setup: Setup) -> None:
        """One field per variable, before the synchronisation: an output
        component finds them by asking at its own synchronisation."""
        self._offered = {
            variable.name: (variable, self.coupler.def_field(
                variable.name, 1, setup.timestep,
                f"units: {variable.units}\n"
                f"standard_name: {variable.standard_name}",
                comp_name=OUTPUT_COMP_NAME))
            for variable in setup.diagnostics}
        self.coupler.log(f"output: offering {len(self._offered)} variables "
                         f"as {OUTPUT_COMP_NAME}")

    def define_after_sync(self, setup: Setup) -> None:
        """Nothing; see `define`."""

    def check(self) -> None:
        """Which variables somebody asked for. If nobody asked for any, that
        is not an error: the run then writes nothing of this component."""
        self._requested = [
            (variable, field) for variable, field in self._offered.values()
            if self.coupler.is_source(field)]
        for variable, _ in self._requested:
            self.coupler.log(f"output:   {variable.name} requested")
        self.coupler.log(f"output: {len(self._requested)} of "
                         f"{len(self._offered)} offered variables requested")

    def send(self, fluxes) -> None:
        """Offer the variables of one radiation call that somebody asked for.

        `fluxes` is what the radiation computed; each variable knows how to
        take its array from it.
        """
        for variable, field in self._requested:
            self.coupler.put(field, variable.value(fluxes))
