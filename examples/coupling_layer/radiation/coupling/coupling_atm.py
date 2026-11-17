# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

"""Everything the radiation component exchanges with the atmosphere.

The radiation component's partner-specific coupling module for the
atmosphere, and the only place in the component where the atmosphere is
named. Its counterpart is
`atmosphere/coupling/coupling_radiation_mod.F90`.

To the model it is a way to receive the state of the atmosphere at a time of
the model's own clock, and to send the radiation computed from it back. The
atmosphere puts its state and waits for the answer, so the model sends once
for every state it receives, before receiving the next.
"""

from __future__ import annotations

from dataclasses import dataclass
from datetime import datetime
import numpy as np

from radiation.coupling.partner_base import Partner, Setup

# The only handle this component has on its counterpart.
ATM_COMP_NAME = "atmosphere"
ATM_GRID_NAME = "atmosphere_grid"

FIELD_AIR_TEMPERATURE = "air_temperature"
FIELD_SURFACE_TEMPERATURE = "surface_temperature"
FIELD_HEATING = "radiative_heating_rate"
FIELD_NET_FLUX = "surface_net_downward_radiative_flux"

# The units this module hands to the model. Checked against what the
# atmosphere declares, because nothing converts them on the way.
TEMPERATURE_UNITS = "K"


def _source(field_name: str) -> str:
    return f"{ATM_COMP_NAME}/{ATM_GRID_NAME}/{field_name}"


@dataclass(frozen=True)
class AtmosphereState:
    """The state of the atmosphere at one radiation call."""

    #: Whether the state is new; false when the coupling period is longer
    #: than the time step and the previous state is repeated
    received: bool
    #: In K, shaped `(levels, cells)`; level 0 is the lowest
    air_temperature: np.ndarray
    #: In K, shaped `(cells,)`
    surface_temperature: np.ndarray


class Atmosphere(Partner):
    """The atmosphere, as the radiation component is coupled to it."""

    def define(self, setup: Setup) -> None:
        """Nothing; see `define_after_sync`."""

    def define_after_sync(self, setup: Setup) -> None:
        """The number of levels and the units come from the atmosphere, so
        nothing is defined before its definitions are visible."""
        coupler = self.coupler
        timestep = setup.timestep

        coupler.require_field(
            ATM_COMP_NAME, ATM_GRID_NAME, FIELD_AIR_TEMPERATURE,
            "its number of levels")
        self.num_levels = coupler.field_collection_size(
            ATM_COMP_NAME, ATM_GRID_NAME, FIELD_AIR_TEMPERATURE)
        coupler.log(f"running on the {self.num_levels} levels of the "
                    f"atmosphere, called every {timestep}")

        for field_name in (FIELD_AIR_TEMPERATURE, FIELD_SURFACE_TEMPERATURE):
            units = coupler.field_attribute(
                ATM_COMP_NAME, ATM_GRID_NAME, field_name, "units")
            if units != TEMPERATURE_UNITS:
                raise coupler.error(
                    f"{_source(field_name)} is offered in '{units}'; this "
                    f"component requires {TEMPERATURE_UNITS}")

        # The exchanges receive into these arrays, and the module keeps them.
        # A step that brings nothing new repeats the previous state, so the
        # arrays are filled before the first exchange.
        self._air_temperature_values = np.zeros(
            (self.num_levels, setup.grid.num_cells))
        self._surface_temperature_values = np.zeros(setup.grid.num_cells)

        def define(name, levels, metadata):
            return coupler.def_field(name, levels, timestep, metadata)

        self._air_temperature = define(
            FIELD_AIR_TEMPERATURE, self.num_levels,
            "units: K\nstandard_name: air_temperature")
        self._surface_temperature = define(
            FIELD_SURFACE_TEMPERATURE, 1,
            "units: K\nstandard_name: surface_temperature")
        self._heating = define(
            FIELD_HEATING, self.num_levels,
            "units: K s-1\nstandard_name: "
            "tendency_of_air_temperature_due_to_radiative_heating")
        self._net_flux = define(
            FIELD_NET_FLUX, 1,
            "units: W m-2\nstandard_name: surface_net_downward_radiative_flux")

    def check(self) -> None:
        """Both received fields are required: a radiation scheme with no
        state to compute from has nothing to do."""
        coupler = self.coupler
        coupler.require_target(
            self._air_temperature, _source(FIELD_AIR_TEMPERATURE))
        coupler.require_target(
            self._surface_temperature, _source(FIELD_SURFACE_TEMPERATURE))
        coupler.warn_if_not_source(self._heating)
        coupler.warn_if_not_source(self._net_flux)
        coupler.log(f"{FIELD_AIR_TEMPERATURE} and "
                    f"{FIELD_SURFACE_TEMPERATURE} are coupled")

    def receive(self, when: datetime) -> AtmosphereState:
        """The state of the atmosphere at `when`, a time of the model clock.

        Raises `CouplingError` if the coupled system labels this exchange with
        another time. In that case, the lag or the coupling period in the
        configuration file disagrees with the time step of this component.
        Without the error, the state would silently belong to a different
        time than the one the radiation computes for.
        """
        coupler = self.coupler
        # read before the exchange it labels
        exchange_time = coupler.field_datetime(self._air_temperature)
        if exchange_time != when:
            raise coupler.error(
                f"{FIELD_AIR_TEMPERATURE} is exchanged for "
                f"{exchange_time.isoformat()} where this component is at "
                f"{when.isoformat()}; the lag or the coupling period of the "
                "couple disagrees with its time step")
        air = coupler.get(
            self._air_temperature, self._air_temperature_values)
        surface = coupler.get(
            self._surface_temperature, self._surface_temperature_values)
        # copies, so that the model may keep a state past the next one
        return AtmosphereState(
            air and surface, self._air_temperature_values.copy(),
            self._surface_temperature_values.copy())

    def send(self, heating: np.ndarray, net_flux: np.ndarray) -> None:
        """Send the radiation computed from the state just received.

        `heating` in K s-1, shaped `(levels, cells)`; `net_flux` in W m-2,
        positive downwards, shaped `(cells,)`.
        """
        self.coupler.put(self._heating, heating)
        self.coupler.put(self._net_flux, net_flux)
