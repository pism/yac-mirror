# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

"""The contract every coupler of the radiation component fulfils.

`Coupler` is the radiation component's wrapper around a coupling library,
stated once as an abstract base class. Python refuses to create an
implementation that lacks one of the abstract methods. A second coupling
library is therefore a second subclass, and the language checks that it is
complete. The implementations are `coupler_yac.CouplerYac` and
`coupler_none.CouplerNone`; `coupler.create` picks one at run time.

Field handles are opaque: whatever `def_field` returns, the caller keeps and
passes back, and never looks into.
"""

from __future__ import annotations

import abc
import logging
from datetime import datetime, timedelta
from typing import Any, NoReturn

import numpy as np

from radiation.model.grid import Grid

_logger = logging.getLogger(__name__)

#: A field handle, as `Coupler.def_field` returns it
Field = Any


class CouplingError(Exception):
    """The coupled system cannot run as configured.

    Raised, never caught by the layer. When it leaves the construction or the
    `with` block of `Coupling`, the layer aborts the coupler, which ends every
    process of the run.
    """


class Coupler(abc.ABC):
    """A coupling library, as the radiation component uses it.

    Created once per process. The constructor brings the library up and
    reads the coupling configuration file; `def_comp` then registers the
    component, after any component of a partner's own has been predefined.
    """

    def __init__(self, comp_name: str):
        self.comp_name = comp_name

    @abc.abstractmethod
    def predef_comp(self, comp_name: str) -> None:
        """Register a component of a partner's own, on the processes of this
        one. Before `def_comp`."""

    @abc.abstractmethod
    def def_comp(self) -> None:
        """Register the component of the model. Ends the registration of
        components."""

    @property
    @abc.abstractmethod
    def rank(self) -> int:
        """Position of this process within the component. After `def_comp`.
        """

    @property
    @abc.abstractmethod
    def size(self) -> int:
        """Number of processes of the component."""

    @abc.abstractmethod
    def def_time(self, start: datetime, end: datetime) -> None:
        """State the period this component runs, on its own calendar."""

    @abc.abstractmethod
    def def_domain(self, grid_name: str, grid: Grid) -> None:
        """Describe the part of the grid this process holds, and the cell
        centres every field of this component lives on.

        `grid` is a `Grid`: regular in longitude and latitude, cyclic in
        longitude, decomposed into whole latitude rows, with global indices
        for its cells and vertices.
        """

    @abc.abstractmethod
    def sync_def(self) -> None:
        """Distribute the definitions so far, without ending the definition
        phase."""

    @abc.abstractmethod
    def field_exists(self, comp_name: str, grid_name: str,
                     field_name: str) -> bool:
        """Whether another component defines this field. After `sync_def`."""

    @abc.abstractmethod
    def field_collection_size(self, comp_name: str, grid_name: str,
                              field_name: str) -> int:
        """Number of levels another component declared for a field.
        After `sync_def`."""

    @abc.abstractmethod
    def field_metadata(self, comp_name: str, grid_name: str,
                       field_name: str) -> str:
        """The metadata another component attached to a field, empty if none.
        After `sync_def`."""

    @abc.abstractmethod
    def def_field(self, field_name: str, collection_size: int,
                  timestep: timedelta, metadata: str,
                  comp_name: str | None = None) -> Field:
        """Declare one field, with its conventions as metadata.

        `collection_size` is the number of levels a value has at each point,
        `timestep` the time step of the field. The field belongs to the
        component of the model. If `comp_name` is given, the field belongs to
        that component, a component registered with `predef_comp`. In both
        cases, the field lives on the cell centres of this grid.
        """

    @abc.abstractmethod
    def enddef(self) -> None:
        """End the definition phase and compute the interpolation weights.

        Called once for the layer, after every partner has defined its fields.
        """

    @abc.abstractmethod
    def field_name(self, field: Field) -> str:
        """The name a field was defined with."""

    @abc.abstractmethod
    def is_source(self, field: Field) -> bool:
        """Whether some couple takes this field. After `enddef`."""

    @abc.abstractmethod
    def is_target(self, field: Field) -> bool:
        """Whether some couple provides this field. After `enddef`."""

    @abc.abstractmethod
    def field_datetime(self, field: Field) -> datetime:
        """The time the next exchange of this field belongs to.

        Read before the exchange it labels: every exchange advances the clock
        of the field.
        """

    @abc.abstractmethod
    def put(self, field: Field, values: np.ndarray) -> bool:
        """Offer one field, shaped `(levels, points)`. Returns whether data
        left. A put past the end of the run raises `CouplingError`."""

    @abc.abstractmethod
    def get(self, field: Field, values: np.ndarray) -> bool:
        """Accept one field into `values`, shaped `(levels, points)`.

        Returns whether new data arrived; `values` is untouched where nothing
        did. Nothing about the end of the run is reported: this component
        ends its loop on its own clock.
        """

    @abc.abstractmethod
    def finalise(self) -> None:
        """Shut the library down. Only after a run that ended normally."""

    @abc.abstractmethod
    def abort(self, error: BaseException) -> NoReturn:
        """End every process of the run because of `error`, raised on this
        one.

        Instead of `finalise`: the other processes may be waiting for this
        one in a collective call or an exchange, and would wait forever.
        """

    # Written against the abstract methods above, so every implementation has
    # them without providing them.

    def error(self, message: str) -> CouplingError:
        """A configuration error of this component, ready to be raised."""
        return CouplingError(f"[{self.comp_name}] configuration: {message}")

    def log(self, message: str) -> None:
        """Report something, once for the component rather than per process.
        """
        if self.rank == 0:
            _logger.info(message)

    def require_field(self, comp_name: str, grid_name: str, field_name: str,
                      purpose: str) -> None:
        """Raise unless another component defines this field.

        `purpose` says what this component takes from it, for the message.
        """
        if not self.field_exists(comp_name, grid_name, field_name):
            raise self.error(
                f"{comp_name}/{grid_name}/{field_name} is not defined; this "
                f"component takes {purpose} from there")

    def field_attribute(self, comp_name: str, grid_name: str,
                        field_name: str, key: str) -> str:
        """One `key: value` line of the metadata of another component's field.

        Empty if there is no such line. The `key: value` convention is this
        example's, not the library's.
        """
        self.require_field(comp_name, grid_name, field_name, key)
        metadata = self.field_metadata(comp_name, grid_name, field_name)
        for line in metadata.splitlines():
            name, separator, value = line.partition(":")
            if separator and name.strip() == key:
                return value.strip()
        return ""

    def warn_if_not_source(self, field: Field) -> None:
        """Log if no couple takes this field. After `enddef`."""
        if not self.is_source(field):
            self.log(f"{self.field_name(field)} is the source of no couple, "
                     "nobody receives it")

    def require_target(self, field: Field, expected_source: str) -> None:
        """Raise unless some couple provides this field. After `enddef`.

        `expected_source` names the expected provider, for the message.
        """
        if not self.is_target(field):
            raise self.error(
                f"no couple provides '{self.field_name(field)}'; this "
                f"component requires it from {expected_source}")
