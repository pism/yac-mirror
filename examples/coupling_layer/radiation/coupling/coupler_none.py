# Copyright (c) 2026 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

"""The radiation component's coupler for a run with no coupling library.

Selected by `--coupler none`. The radiation has no standalone run. A run
that chooses no coupling library is therefore refused when the coupler is
created. The ocean does the same in `ocean/coupling/coupler_none_mod.F90`.

Every abstract method is still implemented, refusing too: Python creates no
instance of a class that leaves one out, so the contract holds for this
implementation as for any other.
"""

from __future__ import annotations

import os
from datetime import datetime, timedelta
from typing import NoReturn

import numpy as np

from radiation.coupling.coupler_base import (
    Coupler, CouplingError, Field)
from radiation.model.grid import Grid


class CouplerNone(Coupler):
    """`Coupler` with no library behind it: every call is refused."""

    def __init__(self, comp_name: str, config_filename: str):
        super().__init__(comp_name)
        self._refuse("the coupler")

    def _refuse(self, operation: str) -> NoReturn:
        raise CouplingError(
            f"[{self.comp_name}] {operation} was asked for, but this run has "
            "no coupling library; this component has no standalone run and "
            "cannot run without one")

    def predef_comp(self, comp_name: str) -> None:
        self._refuse("predef_comp")

    def def_comp(self) -> None:
        self._refuse("def_comp")

    @property
    def rank(self) -> int:
        self._refuse("rank")

    @property
    def size(self) -> int:
        self._refuse("size")

    def def_time(self, start: datetime, end: datetime) -> None:
        self._refuse("def_time")

    def def_domain(self, grid_name: str, grid: Grid) -> None:
        self._refuse("def_domain")

    def sync_def(self) -> None:
        self._refuse("sync_def")

    def field_exists(self, comp_name: str, grid_name: str,
                     field_name: str) -> bool:
        self._refuse("field_exists")

    def field_collection_size(self, comp_name: str, grid_name: str,
                              field_name: str) -> int:
        self._refuse("field_collection_size")

    def field_metadata(self, comp_name: str, grid_name: str,
                       field_name: str) -> str:
        self._refuse("field_metadata")

    def def_field(self, field_name: str, collection_size: int,
                  timestep: timedelta, metadata: str,
                  comp_name: str | None = None) -> Field:
        self._refuse("def_field")

    def enddef(self) -> None:
        self._refuse("enddef")

    def field_name(self, field: Field) -> str:
        self._refuse("field_name")

    def is_source(self, field: Field) -> bool:
        self._refuse("is_source")

    def is_target(self, field: Field) -> bool:
        self._refuse("is_target")

    def field_datetime(self, field: Field) -> datetime:
        self._refuse("field_datetime")

    def put(self, field: Field, values: np.ndarray) -> bool:
        self._refuse("put")

    def get(self, field: Field, values: np.ndarray) -> bool:
        self._refuse("get")

    def finalise(self) -> None:
        self._refuse("finalise")

    def abort(self, error: BaseException) -> NoReturn:
        # No library to hand the abort to. Another module of the process may
        # still have initialised MPI: then every process ends, else this one.
        try:
            import mpi4py
            mpi4py.rc.initialize = False
            from mpi4py import MPI
        except ImportError:
            os.abort()
        if MPI.Is_initialized() and not MPI.Is_finalized():
            MPI.COMM_WORLD.Abort(1)
        os.abort()
