# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

"""The radiation component's basic coupling module.

`Coupling` is the coupling layer as the model sees it: a context manager.
On entry, it brings the coupling up. In between, it describes the grid and
runs the definition phase over the partners of the run. On exit, it shuts the
coupling down, or aborts it if the block or the construction raised. It holds
no field name; the fields are in the partners.

Which partners a run has is the model's setting, handed over once as a
`CouplingConfig`. `setup` returns them as `Partners`. In `Partners`, a
partner the run does not have is `None`. The model tests for `None` only
where it would call the partner.

The definition phase needs a synchronisation point here, as the river's does:
the number of levels comes from the atmosphere.
"""

from __future__ import annotations

import logging
from dataclasses import dataclass
from datetime import datetime, timedelta
from typing import NamedTuple, NoReturn, Sequence

from radiation.coupling import coupler
from radiation.coupling.coupling_atm import Atmosphere
from radiation.coupling.coupling_output import Output
from radiation.coupling.partner_base import Partner, Setup
from radiation.model.grid import Grid

#: Name of the grid this layer describes to the coupling library
GRID_NAME = "radiation_grid"

_logger = logging.getLogger(__name__)


@dataclass(frozen=True)
class CouplingConfig:
    """Which of its optional partners this run couples to.

    A setting of the model, not of the coupled system: it decides which
    fields the component defines at all, and the coupling configuration file
    can only describe couples between fields that exist. The atmosphere is
    not optional and has no entry.
    """

    with_output: bool = False


class Partners(NamedTuple):
    """The partners of this run; an optional one the run lacks is `None`."""

    atmosphere: Atmosphere
    output: Output | None = None

    def present(self) -> list[Partner]:
        """Every partner the run has."""
        return [partner for partner in self if partner is not None]


class Coupling:
    """The coupling of the radiation component, for the duration of a run.

    Created before the model has a grid, which is why the setup is a method
    of its own rather than part of the construction. The configuration of the
    run is needed already here: a partner with a component of its own
    registers it when it is created, before the component of the model is.
    """

    def __init__(self, coupler_name: str, comp_name: str,
                 config_filename: str, config: CouplingConfig):
        """`coupler_name` selects the coupling library; see `coupler`."""
        cpl = coupler.create(coupler_name, comp_name, config_filename)
        self._coupler = cpl
        # Not yet inside the `with` block: `__exit__` would not abort.
        try:
            self._partners = Partners(
                atmosphere=Atmosphere(cpl),
                output=Output(cpl) if config.with_output else None)
            cpl.def_comp()
        except BaseException as error:
            self._abort(error)
        cpl.log("coupling initialised")

    @property
    def rank(self) -> int:
        """Position of this process within the component."""
        return self._coupler.rank

    @property
    def size(self) -> int:
        """Number of processes of the component."""
        return self._coupler.size

    def setup(self, grid: Grid, start: datetime, end: datetime,
              timestep: timedelta, diagnostics: Sequence) -> Partners:
        """State the run period, describe the grid, then let every partner
        define what it needs.

        `start`, `end` and `timestep` are the model clock; `diagnostics` is
        what the model offers to be written out, see `partner.Setup`. Returns
        the partners, through which the model receives and sends.
        """
        cpl = self._coupler
        cpl.def_time(start, end)
        cpl.def_domain(GRID_NAME, grid)

        setup = Setup(grid, timestep, diagnostics)
        partners = self._partners.present()

        for partner in partners:
            partner.define(setup)

        # Before this, other components may still be defining; after it,
        # their definitions can be read.
        cpl.sync_def()
        for partner in partners:
            partner.define_after_sync(setup)

        # End definition phase collectively for all components.
        cpl.enddef()
        cpl.log("interpolation weights computed")

        for partner in partners:
            partner.check()

        return self._partners

    def __enter__(self) -> Coupling:
        return self

    def __exit__(self, exc_type, exc_value, traceback) -> bool:
        """Shut the coupling down after a run that ended normally, abort it
        after an exception.

        Shutting down waits for every other process of the run. After an
        exception on this process, the shutdown would wait forever.
        """
        if exc_type is None:
            self._coupler.log("finalising coupling")
            self._coupler.finalise()
        else:
            self._abort(exc_value)
        return False

    def _abort(self, error: BaseException) -> NoReturn:
        """Log `error` with its traceback, then abort the coupler.

        Logged here because an abort does not return to let it propagate.
        """
        _logger.error("aborting the run", exc_info=error)
        self._coupler.abort(error)
