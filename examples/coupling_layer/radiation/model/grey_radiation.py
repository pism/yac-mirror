# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

"""A grey radiation scheme for columns of equal-mass layers.

Stand-in physics, enough to give heating rates and surface fluxes of a
plausible sign, size and daily cycle:

- solar: the insolation at the top of the column follows the position of the
  sun; each layer absorbs a fixed fraction of the beam passing it, the surface
  reflects a fixed fraction of what reaches it and absorbs the rest;
- thermal: every layer is a grey body of one emissivity, emitting up and down
  and absorbing that fraction of the flux passing it; the surface is black.

Layer 0 is the lowest. Arrays of layer values are shaped `(levels, cells)`.

`DIAGNOSTICS` is what the scheme offers to be written out: the model hands it
to whoever writes, and neither of them has to name a variable.
"""

from __future__ import annotations

from dataclasses import dataclass
from typing import Callable

import numpy as np

SOLAR_CONSTANT = 1361.0                # W m-2
STEFAN_BOLTZMANN = 5.670374419e-8      # W m-2 K-4
GRAVITY = 9.80665                      # m s-2
SPECIFIC_HEAT = 1004.0                 # J kg-1 K-1, dry air at constant p
SURFACE_PRESSURE = 1.0e5               # Pa; the column mass, shared equally
OBLIQUITY = np.deg2rad(23.44)

#: Fraction of the solar beam the whole column absorbs
COLUMN_SOLAR_ABSORPTION = 0.2
#: Fraction of the thermal flux the whole column absorbs
COLUMN_EMISSIVITY = 0.8
#: Fraction of the solar flux the surface reflects
SURFACE_ALBEDO = 0.3


@dataclass(frozen=True)
class RadiativeFluxes:
    """What one call of the scheme computes."""

    #: Heating rate of each layer, in K s-1, shaped `(levels, cells)`
    heating: np.ndarray
    #: Net radiation at the surface, positive downwards, in W m-2
    surface_net: np.ndarray
    #: Solar radiation reaching the top of the column, in W m-2
    toa_incoming_shortwave: np.ndarray
    #: Thermal radiation leaving the top of the column, in W m-2
    toa_outgoing_longwave: np.ndarray


@dataclass(frozen=True)
class Variable:
    """One quantity the scheme offers to be written out."""

    name: str
    units: str
    standard_name: str
    #: Takes the `RadiativeFluxes` of a call, returns the values, `(cells,)`
    value: Callable[[RadiativeFluxes], np.ndarray]


DIAGNOSTICS = (
    Variable("toa_incoming_shortwave_flux", "W m-2",
             "toa_incoming_shortwave_flux",
             lambda fluxes: fluxes.toa_incoming_shortwave),
    Variable("toa_outgoing_longwave_flux", "W m-2",
             "toa_outgoing_longwave_flux",
             lambda fluxes: fluxes.toa_outgoing_longwave),
    Variable("surface_net_downward_radiative_flux", "W m-2",
             "surface_net_downward_radiative_flux",
             lambda fluxes: fluxes.surface_net),
)


def _per_layer(column_fraction, num_levels):
    """Fraction per layer that gives `column_fraction` over all of them."""
    return 1.0 - (1.0 - column_fraction) ** (1.0 / num_levels)


def _solar_declination(when):
    """Latitude of the subsolar point; a circular orbit is close enough."""
    day = when.timetuple().tm_yday
    return -OBLIQUITY * np.cos(2.0 * np.pi * (day + 10) / 365.0)


def _hour_angle_at_greenwich(when):
    hours = when.hour + when.minute / 60.0 + when.second / 3600.0
    return 2.0 * np.pi * hours / 24.0 - np.pi


def subsolar_longitude(when):
    """Longitude, in degrees east, where the sun stands highest at `when`."""
    return np.rad2deg(-_hour_angle_at_greenwich(when)) % 360.0


def cos_solar_zenith(lon, lat, when):
    """Cosine of the solar zenith angle; negative where it is night."""
    declination = _solar_declination(when)
    hour_angle = _hour_angle_at_greenwich(when) + lon
    return (np.sin(lat) * np.sin(declination) +
            np.cos(lat) * np.cos(declination) * np.cos(hour_angle))


def compute(air_temperature, surface_temperature,
            cos_zenith) -> RadiativeFluxes:
    """The radiation of one call.

    `air_temperature` in K, shaped `(levels, cells)`; `surface_temperature`
    in K and `cos_zenith`, shaped `(cells,)`.
    """
    num_levels = air_temperature.shape[0]
    emissivity = _per_layer(COLUMN_EMISSIVITY, num_levels)
    solar_absorption = _per_layer(COLUMN_SOLAR_ABSORPTION, num_levels)

    absorbed = np.zeros_like(air_temperature)          # W m-2 per layer
    emission = emissivity * STEFAN_BOLTZMANN * air_temperature ** 4

    # Thermal, upwards from the surface, and out at the top ...
    upward = STEFAN_BOLTZMANN * surface_temperature ** 4
    surface_emission = upward
    for level in range(num_levels):
        absorbed[level] += emissivity * upward - emission[level]
        upward = (1.0 - emissivity) * upward + emission[level]

    # ... and downwards from the top, where nothing enters.
    downward = np.zeros_like(surface_temperature)
    for level in reversed(range(num_levels)):
        absorbed[level] += emissivity * downward - emission[level]
        downward = (1.0 - emissivity) * downward + emission[level]
    thermal_at_surface = downward

    # Solar, downwards; what the surface reflects leaves the column.
    toa_incoming_shortwave = SOLAR_CONSTANT * np.maximum(cos_zenith, 0.0)
    beam = toa_incoming_shortwave
    for level in reversed(range(num_levels)):
        absorbed[level] += solar_absorption * beam
        beam = (1.0 - solar_absorption) * beam
    solar_at_surface = (1.0 - SURFACE_ALBEDO) * beam

    layer_mass = SURFACE_PRESSURE / GRAVITY / num_levels    # kg m-2
    return RadiativeFluxes(
        heating=absorbed / (SPECIFIC_HEAT * layer_mass),
        surface_net=solar_at_surface + thermal_at_surface - surface_emission,
        toa_incoming_shortwave=toa_incoming_shortwave,
        toa_outgoing_longwave=upward)
