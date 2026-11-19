#!/usr/bin/env python3

# Copyright (c) 2024 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

##
# @file test_core.py
# @test
# Simple tests using python core API

try:
    from mpi4py import MPI  # calls MPI_Init with some special treatments
    comm = MPI.COMM_WORLD
    rank = comm.rank
except:
    comm = None
    rank = 0

from yac.core import (BasicGrid,
                      InterpField,
                      InterpolationStack,
                      compute_weights,
                      version,
                      yac_location,
                      yac_weight_file_on_existing,
                      lonlat2xyz,
                      get_io_ranks,
                      )
import numpy as np
import sys
import asyncio
import logging

logging.basicConfig(level=logging.WARNING, format=f'%(name)s rank={rank} - %(levelname)s - %(message)s')
logging.getLogger("yac.core").setLevel(logging.INFO)

logging.getLogger("yac.core").info(f"YAC core version: {version()}")

grid_dir = sys.argv[1]

reg_grid = BasicGrid.reg_2d_new("reg_grid",
                                np.linspace(-2, 2, 20),
                                np.linspace(-1.5, 1.5, 20))
reg_grid.set_core_mask(yac_location.YAC_LOC_CORNER, np.ones(400, dtype=int))

# assert that set_global_index raises an exception if indices are out of bounds
try:
    reg_grid.set_global_index(yac_location.YAC_LOC_CORNER, range(10**99, 10**99+400))
    raise RuntimeError("set_global_index did not throw an exception for very large indices.")
except AssertionError:
    pass

reg_grid.set_global_index(yac_location.YAC_LOC_CORNER, range(400))
reg_grid.to_file("reg_grid.nc", comm)

coords = reg_grid.add_coordinates(yac_location.YAC_LOC_CORNER)

assert reg_grid.check_coordinates(is_fatal=True) == False

src_field = InterpField(coords)

icon_grid, icon_cell_field = BasicGrid.read_icon(grid_dir+"icon_grid_R02B01.nc",
                                                 "icon", comm=comm)

interp_stack = InterpolationStack.from_list([("nnn", {"n": 3, "max_search_distance": 2.}),
                                             ("fixed", {"value": 42.0})])

weights = compute_weights(interp_stack,
                          src_field,
                          icon_cell_field)

weights.write_to_file("weights.nc", on_existing=yac_weight_file_on_existing.YAC_WEIGHT_FILE_OVERWRITE)

interpolate = weights.get_interpolation(collection_selection=[1, 4, 2])

src_size = src_field.basic_grid.get_data_size(yac_location.YAC_LOC_CORNER)
src = np.stack([i*np.ones(src_size, dtype=np.float64) for i in range(5)], axis=0)

tgt = interpolate(src)
assert np.all(tgt[0,...] == 1.0), f"Wrong result: {tgt=}"
assert np.all(tgt[1,...] == 4.0), f"Wrong result: {tgt=}"
assert np.all(tgt[2,...] == 2.0), f"Wrong result: {tgt=}"

local_is_io, io_ranks = get_io_ranks()
assert local_is_io == True
assert len(io_ranks) == 1
assert io_ranks[0] == 0

async def _main():
    tgt = await interpolate.execute_async(src)
    assert np.all(tgt[0,...] == 1.0), f"Wrong result: {tgt=}"
    assert np.all(tgt[1,...] == 4.0), f"Wrong result: {tgt=}"
    assert np.all(tgt[2,...] == 2.0), f"Wrong result: {tgt=}"

asyncio.run(_main())

# a process without target points gets an empty result
empty_tgt_grid = BasicGrid.empty("empty_tgt_grid")
empty_tgt_field = InterpField(
    empty_tgt_grid.add_coordinates(yac_location.YAC_LOC_CORNER))
interpolate = compute_weights(
    interp_stack, src_field, empty_tgt_field).get_interpolation(
        collection_size=2)
tgt = interpolate(src[:2])
assert tgt.shape == (2, 0), f"Wrong result shape: {tgt.shape=}"
tgt = asyncio.run(interpolate.execute_async(src[:2]))
assert tgt.shape == (2, 0), f"Wrong result shape: {tgt.shape=}"

# a process without source points passes an empty source field
empty_src_grid = BasicGrid.empty("empty_src_grid")
empty_src_field = InterpField(
    empty_src_grid.add_coordinates(yac_location.YAC_LOC_CORNER))
fixed_stack = InterpolationStack.from_list([("fixed", {"value": 42.0})])
interpolate = compute_weights(
    fixed_stack, empty_src_field, icon_cell_field).get_interpolation(
        collection_size=2, frac_mask_fallback_value=0.0)
empty_src = np.zeros((2, 0))
tgt = interpolate(empty_src)
assert np.all(tgt == 42.0), f"Wrong result: {tgt=}"
tgt = interpolate(empty_src, frac_mask=empty_src)
assert np.all(tgt == 42.0), f"Wrong result: {tgt=}"
tgt = asyncio.run(interpolate.execute_async(empty_src))
assert np.all(tgt == 42.0), f"Wrong result: {tgt=}"
