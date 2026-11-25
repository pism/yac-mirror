# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

"""The YAC implementation of the radiation component's coupler.

The only module of this component that imports `yac`. `coupler.create`
imports it when a run selects it, and only then, so a run that selects
another implementation never loads the library.
"""

from __future__ import annotations

from datetime import datetime, timedelta
from typing import NoReturn

import numpy as np

import yac

from radiation.coupling.coupler_base import Coupler, CouplingError, Field
from radiation.model.grid import Grid


def _seconds(step: timedelta) -> str:
    """`step` in whole seconds, as the coupling library takes it."""
    seconds = step.total_seconds()
    if seconds <= 0 or seconds != int(seconds):
        raise ValueError(f"{step} is not a positive whole number of seconds")
    return str(int(seconds))


class CouplerYac(Coupler):
    """`Coupler` on YAC. Every method is documented in `Coupler`."""

    def __init__(self, comp_name: str, config_filename: str):
        """No communicator: the library splits `MPI_COMM_WORLD` itself."""
        super().__init__(comp_name)
        self._instance = yac.YAC()
        self._instance.read_config_yaml(config_filename)
        self._comp = None
        self._predefined = {}
        self._grid_name = None
        self._points = None

    def predef_comp(self, comp_name: str) -> None:
        self._predefined[comp_name] = self._instance.predef_comp(comp_name)

    def def_comp(self) -> None:
        self._comp = self._instance.def_comp(self.comp_name)

    @property
    def rank(self) -> int:
        return self._comp.rank

    @property
    def size(self) -> int:
        return self._comp.size

    def def_time(self, start: datetime, end: datetime) -> None:
        self._instance.def_datetime(start.isoformat(), end.isoformat())

    def def_domain(self, grid_name: str, grid: Grid) -> None:
        # Cyclic in longitude, so the last longitude edge is the first one and
        # is not repeated. Two neighbouring processes both hold the vertex row
        # between them. The global indices make it one row.
        self._grid_name = grid_name
        yac_grid = yac.Reg2dGrid(
            grid_name, grid.x_vertices, grid.y_vertices, cyclic=[True, False])
        yac_grid.set_global_index(grid.global_cell_index, yac.Location.CELL)
        yac_grid.set_global_index(
            grid.global_vertex_index, yac.Location.CORNER)
        self._points = yac_grid.def_points(
            yac.Location.CELL, grid.x_cells, grid.y_cells)

    def sync_def(self) -> None:
        self._instance.sync_def()

    def field_exists(self, comp_name: str, grid_name: str,
                     field_name: str) -> bool:
        instance = self._instance
        return (comp_name in instance.component_names and
                grid_name in instance.get_comp_grid_names(comp_name) and
                field_name in instance.get_field_names(comp_name, grid_name))

    def field_collection_size(self, comp_name: str, grid_name: str,
                              field_name: str) -> int:
        return self._instance.get_field_collection_size(
            comp_name, grid_name, field_name)

    def field_metadata(self, comp_name: str, grid_name: str,
                       field_name: str) -> str:
        return self._instance.get_field_metadata(
            comp_name, grid_name, field_name) or ""

    def def_field(self, field_name: str, collection_size: int,
                  timestep: timedelta, metadata: str,
                  comp_name: str | None = None) -> Field:
        comp = (self._comp if comp_name is None
                else self._predefined[comp_name])
        field = yac.Field.create(
            field_name, comp, self._points, collection_size,
            _seconds(timestep), yac.TimeUnit.SECOND)
        # The bindings take the metadata as bytes and every name as str.
        self._instance.def_field_metadata(
            comp_name or self.comp_name, self._grid_name, field_name,
            metadata.encode())
        return field

    def enddef(self) -> None:
        self._instance.enddef()

    def field_name(self, field: Field) -> str:
        return field.name

    def is_source(self, field: Field) -> bool:
        return field.role == yac.ExchangeType.SOURCE

    def is_target(self, field: Field) -> bool:
        return field.role == yac.ExchangeType.TARGET

    def field_datetime(self, field: Field) -> datetime:
        return datetime.fromisoformat(field.datetime)

    def put(self, field: Field, values: np.ndarray) -> bool:
        action = field.put(values)
        # YAC only warns about this, and the warning is easily missed in the
        # output of a coupled run.
        if action.out_of_bound:
            raise self.error(
                f"field '{field.name}' was put past the end of the run; the "
                "component and the configured end date disagree")
        return action in (yac.Action.COUPLING, yac.Action.PUT_FOR_RESTART)

    def get(self, field: Field, values: np.ndarray) -> bool:
        _, action = field.get(values)
        return not action.update_only

    def finalise(self) -> None:
        self._instance.cleanup()

    def abort(self, error: BaseException) -> NoReturn:
        if not isinstance(error, CouplingError):
            # Name the component in the report, as a CouplingError does.
            # Reported where the error was raised, not here.
            error = CouplingError(
                f"[{self.comp_name}] {type(error).__name__}: {error}"
            ).with_traceback(error.__traceback__)
        yac.abort(error)
