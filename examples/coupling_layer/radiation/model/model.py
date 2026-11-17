# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

r"""\example coupling_layer/radiation/model/model.py
The radiation model of the `coupling_layer` example: it is a grey radiation
scheme that runs as a component of its own, on a coarse regular
longitude-latitude grid it builds for itself. It receives the state of the
atmosphere, computes the radiative heating of each layer and the net
radiation at the surface, and returns both. The other components are
\ref coupling_layer/atmosphere/model/model.F90 "atmosphere/model/model.F90",
\ref coupling_layer/ocean/model/model.F90 "ocean/model/model.F90",
\ref coupling_layer/river/model/model.c "river/model/model.c" and
\ref coupling_layer/output/diagnostic_output.py "output/diagnostic_output.py".

The model follows the same design as the other components, written with
Python idioms. The model opens the coupling as a context manager before it
builds its grid. The context manager closes the coupling at the end of the
run.

The coupling returns the partners of the run as one object:
 - the atmosphere: the model receives the atmospheric state from it and sends
   the radiative fluxes back to it.
 - the output: an optional partner. In a run without it, the object holds
   `None` in its place.

The model tests for the optional partner only where it calls that partner.
The model tests no flag of the coupling, allocates no buffer for the layer
and calls no finalisation routine.

Like the atmosphere and the ocean it runs its own clock: a run period and a
time step of its own, and a loop over the times they give. The model ends
this loop itself, never because of anything the coupling reports. The
coupling is told that period and checks the exchanges against it.

Like the other models it contains no `yac` import, no field or grid object of
the coupling library and no action. The coupling layer is the package
`radiation.coupling`; `radiation.coupling.coupler_yac` is the only module of
it that imports `yac`.

The atmosphere determines the number of levels of a column, and the model
receives this number with the state. The grid belongs to the model alone. The
atmosphere does not need to know it.

Run with `examples/coupling_layer` on `PYTHONPATH`:

    python -m radiation -c ../../input/coupling_layer.yaml
"""

from __future__ import annotations

import argparse
import logging
import sys
from datetime import datetime, timedelta
from typing import Iterator

from radiation.coupling import Coupling, CouplingConfig, coupler
from radiation.model import grey_radiation
from radiation.model.grid import Grid

COMP_NAME = "radiation"

#: The model clock (here as constants, but usually read from a namelist)
START = datetime(2026, 1, 1, 0, 0)
END = datetime(2026, 1, 1, 6, 0)
#: How often the radiation scheme is called
TIMESTEP = timedelta(hours=1)

#: 20 degree cells: coarser than the grid of the atmosphere, as radiation
#: grids usually are
NUM_LON, NUM_LAT = 18, 9

_logger = logging.getLogger(__name__)


def parse_args(argv=None) -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        prog="python -m radiation",
        description="The radiation component of the coupling_layer example.")
    parser.add_argument(
        "-c", "--config", default="coupling_layer.yaml",
        help="coupling configuration file")
    # Which coupling library the layer runs through is a setting of the
    # model; the layer says which ones exist.
    parser.add_argument(
        "--coupler", default=coupler.DEFAULT_NAME,
        choices=sorted(coupler.IMPLEMENTATIONS),
        help="coupling library to run the coupling through")
    # Which optional partners this run has is a setting of the model too: it
    # decides which fields the component defines at all.
    parser.add_argument(
        "--output-coupling", action="store_true",
        help="offer the diagnostics of the scheme to be written out")
    return parser.parse_args(argv)


def model_times(start: datetime, end: datetime,
                step: timedelta) -> Iterator[datetime]:
    """The time at the end of every time step from `start` to `end`.

    The model computes at the end of a step, from the state at that time; the
    couples carry a lag of one step for that reason.
    """
    when = start + step
    while when <= end:
        yield when
        when += step


def main(argv=None) -> int:
    args = parse_args(argv)
    logging.basicConfig(
        format=f" [{COMP_NAME}] %(message)s", level=logging.INFO,
        stream=sys.stdout)

    config = CouplingConfig(with_output=args.output_coupling)

    with Coupling(args.coupler, COMP_NAME, args.config, config) as coupling:

        grid = Grid(NUM_LON, NUM_LAT, coupling.rank, coupling.size)
        partners = coupling.setup(
            grid, START, END, TIMESTEP, grey_radiation.DIAGNOSTICS)
        atmosphere = partners.atmosphere
        is_root = coupling.rank == 0

        if is_root:
            _logger.info("starting time loop")

        # The model's own time loop, bounded by its own run length.
        for when in model_times(START, END, TIMESTEP):
            state = atmosphere.receive(when)
            cos_zenith = grey_radiation.cos_solar_zenith(
                grid.cell_lon, grid.cell_lat, when)
            fluxes = grey_radiation.compute(
                state.air_temperature, state.surface_temperature, cos_zenith)
            atmosphere.send(fluxes.heating, fluxes.surface_net)

            # An optional partner: called if the run has it, and not
            # otherwise. Nothing else in the model knows whether it does.
            if partners.output is not None:
                partners.output.send(fluxes)

            if is_root:
                _logger.info(
                    "%s: state %s, sun overhead at %5.1fE", when.isoformat(),
                    "new" if state.received else "unchanged",
                    grey_radiation.subsolar_longitude(when))

    return 0


if __name__ == "__main__":
    sys.exit(main())
