# Copyright (c) 2024 The YAC Authors
#
# SPDX-License-Identifier: BSD-3-Clause

# This module is compiled by Cython in "pure Python mode": it is valid Python
# syntax, so ordinary Python tooling can read it, but it is *not* importable as
# plain Python -- every declaration below resolves against the C declarations in
# the accompanying core.pxd.

# Keeps ruff from flagging the forward references to cdef classes below (F821).
# Cython ignores PEP 563, so this does not affect the generated C.
from __future__ import annotations

import cython
import numpy as _np
import numpy.typing as _npt
from cython.cimports.libc.stdint import SIZE_MAX
from cython.cimports.libc.stdlib import malloc, free
# The C declarations in the accompanying core.pxd, under an explicit namespace
# so that Python tooling sees where they come from.
from cython.cimports.yac import core as c
from warnings import warn
from collections import namedtuple
from collections.abc import Sequence
from types import coroutine
import logging

logger = logging.getLogger("yac.core")
logger.addHandler(logging.NullHandler())


def version():
    """
    Returns the YAC core library version string.

    @see yac_get_core_version
    """
    return bytes.decode(c.yac_get_core_version())


def lonlat2xyz(lon, lat):
    clat = _np.cos(lat)
    slat = _np.sin(lat)
    return clat * _np.cos(lon), clat * _np.sin(lon), slat


@cython.cfunc
def _decode(c_str: cython.p_const_char) -> object:
    if c_str == cython.NULL:
        return None
    return bytes.decode(c_str)


@cython.cfunc
@cython.exceptval(-1)
def get_c_comm(
  comm,
  c_comm: cython.pointer[c.MPI_Comm]
) -> cython.int:
    """
    Convert comm into an MPI_Comm.
    Comm can be given as an fortran comm (int) or as an mpi4py.Comm
    """
    try:
        from mpi4py import MPI
        if isinstance(comm, MPI.Comm):
            comm = comm.py2f()
    except Exception:
        pass
    if comm is None:
        c_comm[0] = c.MPI_COMM_WORLD
    elif isinstance(comm, int):
        c_comm[0] = c.MPI_Comm_f2c(comm)
    else:
        raise ValueError("Invalid communicator")

    return 0


@cython.cfunc
def _c_buffer_as_array(ptr: cython.p_char, nbytes: cython.Py_ssize_t,
                       dtype, writable: cython.bint) -> object:
    """
    Expose `nbytes` of C memory at `ptr` as a numpy array of `dtype`, without
    copying. Replaces the `<dtype[:n]>ptr` memoryview cast, which has no
    equivalent in pure Python mode.
    """
    flags: cython.int = c.PyBUF_WRITE if writable else c.PyBUF_READ
    return _np.frombuffer(c.PyMemoryView_FromMemory(ptr, nbytes, flags), dtype=dtype)


@cython.cfunc
def _yac_int_dtype() -> object:
    """
    The numpy dtype matching the C `yac_int` typedef (signed, 4 or 8 bytes).
    """
    itemsize = cython.sizeof(c.yac_int)
    dtype = _np.dtype({4: _np.int32, 8: _np.int64}.get(itemsize))
    assert dtype.itemsize == itemsize, "dtype detected did not work"
    return dtype


def _to_yac_int_np_array(arr):
    dtype = _yac_int_dtype()
    info = _np.iinfo(dtype)
    assert _np.min(arr) >= info.min and _np.max(arr) <= info.max, \
        f"Indices must be within the valid range for yac_int ({info.min:_} to {info.max:_})"
    return _np.ascontiguousarray(arr, dtype=dtype)


### Initialization
logger.info("Initializing MPI")
c.yac_mpi_init()
logger.info("Initializing yaxt")
c.yac_yaxt_init(c.MPI_COMM_WORLD)

Coordinates = namedtuple("Coordinates", ["basic_grid", "location", "coord_idx"])
Mask = namedtuple("Mask", ["basic_grid", "location", "mask_idx"])


@cython.cclass
class BasicGrid:
    _ptr: cython.pointer[c.yac_basic_grid]

    def __init__(self, yac_basic_grid_ptr):
        raise TypeError("This class cannot be instantiated directly.")

    def __del__(self):
        logger.info("calling yac_basic_grid_delete")
        c.yac_basic_grid_delete(self._ptr)

    @staticmethod
    @cython.cfunc
    def from_ptr(
        basic_grid_ptr: cython.pointer[c.yac_basic_grid]
    ) -> BasicGrid:
        basic_grid: BasicGrid = BasicGrid.__new__(BasicGrid)
        basic_grid._ptr = basic_grid_ptr
        return basic_grid

    def to_file(self, filename, comm=None):
        filename_bytes = filename.encode()
        _filename: cython.p_const_char = filename_bytes
        c_comm: c.MPI_Comm = c.MPI_COMM_NULL
        get_c_comm(comm, cython.address(c_comm))
        logger.info("calling yac_basic_grid_to_file_parallel")
        with cython.nogil:
            c.yac_basic_grid_to_file_parallel(self._ptr, _filename, c_comm)

    @property
    def name(self):
        return _decode(c.yac_basic_grid_get_name(self._ptr))

    def __str__(self):
        return f"yac_basic_grid(name={self.name})"

    def get_data_size(self, location: c.yac_location):
        logger.info("calling yac_basic_grid_get_data_size")
        return c.yac_basic_grid_get_data_size(self._ptr, location)

    def set_global_index(self,
                         location: c.yac_location,
                         indices):
        data: cython.pointer[c.yac_basic_grid_data]
        grid_global_ids: cython.pointer[cython.pointer[c.yac_int]]
        count: cython.size_t = self.get_data_size(location)
        indices = _to_yac_int_np_array(indices)
        data = c.yac_basic_grid_get_data(self._ptr)
        assert indices.shape == (count,), "Wrong indices shape"
        if location == c.YAC_LOC_CELL:
            grid_global_ids = cython.address(data.cell_ids)
        elif location == c.YAC_LOC_CORNER:
            grid_global_ids = cython.address(data.vertex_ids)
        elif location == c.YAC_LOC_EDGE:
            grid_global_ids = cython.address(data.edge_ids)
        else:
            raise RuntimeError("Invalid location")
        if grid_global_ids[0] == cython.NULL:
            grid_global_ids[0] = cython.cast(
                cython.pointer[c.yac_int], malloc(count * cython.sizeof(c.yac_int)))
        logger.info("setting global index")
        if count > 0:
            _c_buffer_as_array(cython.cast(cython.p_char, grid_global_ids[0]),
                               count * cython.sizeof(c.yac_int),
                               _yac_int_dtype(), True)[:] = indices

    def set_core_mask(self, location: c.yac_location, mask):
        data: cython.pointer[c.yac_basic_grid_data]
        grid_core_mask: cython.pointer[cython.p_int]
        count: cython.int = self.get_data_size(location)
        data = c.yac_basic_grid_get_data(self._ptr)
        mask = _np.ascontiguousarray(mask, dtype=_np.intc)
        assert mask.shape == (count,), "Wrong mask shape"
        if location == c.YAC_LOC_CELL:
            grid_core_mask = cython.address(data.core_cell_mask)
        elif location == c.YAC_LOC_CORNER:
            grid_core_mask = cython.address(data.core_vertex_mask)
        elif location == c.YAC_LOC_EDGE:
            grid_core_mask = cython.address(data.core_edge_mask)
        else:
            raise RuntimeError("Invalid location")
        if grid_core_mask[0] == cython.NULL:
            grid_core_mask[0] = cython.cast(
                cython.p_int, malloc(count * cython.sizeof(cython.int)))
        logger.info("setting core mask")
        if count > 0:
            _c_buffer_as_array(cython.cast(cython.p_char, grid_core_mask[0]),
                               count * cython.sizeof(cython.int),
                               _np.intc, True)[:] = mask

    def add_coordinates(self,
                        location: c.yac_location,
                        lon=None,
                        lat=None):
        assert (lon is None) == (lat is None), "lon and lat must both be either set or unset."
        coords_view: cython.double[:, ::1]
        coords_len: cython.size_t = 0
        coords_ptr: c.yac_coordinate_pointer = cython.NULL
        idx: cython.size_t = SIZE_MAX
        if lon is not None:
            coords_xyz = _np.stack(lonlat2xyz(lon, lat), axis=-1)
            coords_view = _np.ascontiguousarray(coords_xyz, dtype=_np.double)
            coords_ptr = cython.cast(
                c.yac_coordinate_pointer, cython.address(coords_view[0, 0]))
            coords_len = len(coords_view)
            logger.info("calling yac_basic_grid_add_coordinates")
            idx = c.yac_basic_grid_add_coordinates(
                self._ptr,
                location,
                coords_ptr,
                coords_len)
        return Coordinates(basic_grid=self, location=location, coord_idx=idx)

    def add_mask(self,
                 location: c.yac_location,
                 mask,
                 mask_name: str | None = None
                 ):
        mask_view: cython.int[:] = _np.ascontiguousarray(_np.asarray(mask), dtype=_np.intc)
        _mask_name: cython.p_const_char = cython.NULL
        if mask_name is not None:
            mask_name_bytes = mask_name.encode()
            _mask_name = mask_name_bytes
            logger.info("calling yac_basic_grid_add_mask")
        idx: cython.size_t = c.yac_basic_grid_add_mask(
            self._ptr,
            location,
            cython.cast(cython.p_int, cython.address(mask_view[0])),
            len(mask), _mask_name)
        return Mask(basic_grid=self, location=location, mask_idx=idx)

    def check_coordinates(self, is_fatal: bool = True):
        logger.info("calling yac_basic_grid_check_coordinates")
        return c.yac_basic_grid_check_coordinates(self._ptr, 1 if is_fatal else 0) != 0

    @classmethod
    def read_icon(cls,
                  filename: str,
                  gridname: str,
                  comm=None,
                  mask_valid_values=None):

        filename_bytes = filename.encode()
        _filename: cython.p_const_char = filename_bytes
        gridname_bytes = gridname.encode()
        _gridname: cython.p_const_char = gridname_bytes
        c_comm: c.MPI_Comm = c.MPI_COMM_NULL
        get_c_comm(comm, cython.address(c_comm))
        _yac_basic_grid = cython.declare(cython.pointer[c.yac_basic_grid])
        cell_coordinate_idx = cython.declare(cython.size_t)
        cell_mask = cython.declare(cython.p_int)

        logger.info("calling yac_read_icon_basic_grid_parallel_2")
        c.yac_read_icon_basic_grid_parallel_2(
            _filename, _gridname, c_comm,
            cython.address(_yac_basic_grid),
            cython.address(cell_coordinate_idx), cython.address(cell_mask))

        basic_grid = BasicGrid.from_ptr(_yac_basic_grid)
        cell_coords = Coordinates(basic_grid=basic_grid,
                                  location=c.YAC_LOC_CELL,
                                  coord_idx=cell_coordinate_idx)

        _cell_mask = None
        if cell_mask != cython.NULL and mask_valid_values is not None:
            num_cells = basic_grid.get_data_size(c.YAC_LOC_CELL)
            _cell_mask = basic_grid.add_mask(
                c.YAC_LOC_CELL,
                _np.isin(_c_buffer_as_array(cython.cast(cython.p_char, cell_mask),
                                            num_cells * cython.sizeof(cython.int),
                                            _np.intc, False),
                         mask_valid_values))

        return basic_grid, InterpField(cell_coords, _cell_mask)

    @classmethod
    def read_scrip(cls,
                   grid_filename,
                   mask_filename,
                   grid_name,
                   name,
                   valid_mask_value=1,
                   use_ll_edges=False,
                   ):
        cell_coord_idx = cython.declare(cython.size_t)
        duplicated_cell_idx = cython.declare(cython.pointer[cython.size_t])
        orig_cell_global_ids = cython.declare(cython.pointer[c.yac_int])
        nbr_duplicated_cells = cython.declare(cython.size_t)
        ptr: cython.pointer[c.yac_basic_grid]
        grid_filename_bytes = grid_filename.encode()
        _grid_filename: cython.p_const_char = grid_filename_bytes
        mask_filename_bytes = mask_filename.encode()
        _mask_filename: cython.p_const_char = mask_filename_bytes
        grid_name_bytes = grid_name.encode()
        _grid_name: cython.p_const_char = grid_name_bytes
        name_bytes = name.encode()
        _name: cython.p_const_char = name_bytes
        _valid_mask_value: cython.int = valid_mask_value
        _use_ll_edges: cython.int = use_ll_edges
        logger.info("calling yac_read_scrip_basic_grid")
        with cython.nogil:
            ptr = c.yac_read_scrip_basic_grid(
                _grid_filename,
                _mask_filename,
                _grid_name,
                _valid_mask_value,
                _name,
                _use_ll_edges,
                cython.address(cell_coord_idx),
                cython.address(duplicated_cell_idx),
                cython.address(orig_cell_global_ids),
                cython.address(nbr_duplicated_cells))
        basic_grid = BasicGrid.from_ptr(ptr)
        return (basic_grid,
                InterpField(Coordinates(basic_grid=basic_grid,
                                        location=c.YAC_LOC_CELL,
                                        coord_idx=cell_coord_idx)),
                )

    @classmethod
    @cython.boundscheck(False)
    def reg_2d_new(cls, name, lon_vertices, lat_vertices, cyclic=[False, False]):
        x: cython.const[cython.double][::1] = _np.ascontiguousarray(lon_vertices, dtype=_np.double)
        y: cython.const[cython.double][::1] = _np.ascontiguousarray(lat_vertices, dtype=_np.double)
        name_bytes = name.encode()
        _name: cython.p_const_char = name_bytes
        _len: cython.size_t[2] = [len(x), len(y)]
        _cyclic: cython.int[2] = cyclic
        ptr: cython.pointer[c.yac_basic_grid]
        logger.info("calling yac_basic_grid_reg_2d_new")
        with cython.nogil:
            ptr = c.yac_basic_grid_reg_2d_new(
                _name, _len, _cyclic,
                cython.cast(cython.p_double, cython.address(x[0])),
                cython.cast(cython.p_double, cython.address(y[0])))
        return BasicGrid.from_ptr(ptr)

    @classmethod
    @cython.boundscheck(False)
    def unstruct_new(cls,
                     name: str,
                     num_vertices_per_cell,
                     x_vertices,
                     y_vertices,
                     cell_to_vertex,
                     lonlat_edges=False):
        assert len(x_vertices) == len(y_vertices)
        _num_vertices_per_cell: cython.int[:] = _np.ascontiguousarray(num_vertices_per_cell, dtype=_np.intc)
        _x_vertices: cython.double[:] = _np.ascontiguousarray(x_vertices, dtype=_np.double)
        _y_vertices: cython.double[:] = _np.ascontiguousarray(y_vertices, dtype=_np.double)
        _cell_to_vertex: cython.int[:] = _np.ascontiguousarray(cell_to_vertex, dtype=_np.intc)
        ptr: cython.pointer[c.yac_basic_grid]
        name_bytes = name.encode()
        _name: cython.p_const_char = name_bytes
        nbr_vertices: cython.size_t = len(x_vertices)
        nbr_cells: cython.size_t = len(num_vertices_per_cell)
        if lonlat_edges:
            logger.info("calling yac_basic_grid_unstruct_ll_new")
            with cython.nogil:
                ptr = c.yac_basic_grid_unstruct_ll_new(
                    _name,
                    nbr_vertices,
                    nbr_cells,
                    cython.cast(cython.p_int, cython.address(_num_vertices_per_cell[0])),
                    cython.cast(cython.p_double, cython.address(_x_vertices[0])),
                    cython.cast(cython.p_double, cython.address(_y_vertices[0])),
                    cython.cast(cython.p_int, cython.address(_cell_to_vertex[0])))
        else:
            logger.info("calling yac_basic_grid_unstruct_new")
            with cython.nogil:
                ptr = c.yac_basic_grid_unstruct_new(
                    _name,
                    nbr_vertices,
                    nbr_cells,
                    cython.cast(cython.p_int, cython.address(_num_vertices_per_cell[0])),
                    cython.cast(cython.p_double, cython.address(_x_vertices[0])),
                    cython.cast(cython.p_double, cython.address(_y_vertices[0])),
                    cython.cast(cython.p_int, cython.address(_cell_to_vertex[0])))
        return BasicGrid.from_ptr(ptr)

    @classmethod
    @cython.boundscheck(False)
    def unstruct_edge_new(cls,
                          name: str,
                          num_edges_per_cell,
                          x_vertices,
                          y_vertices,
                          cell_to_edge,
                          edge_to_vertex,
                          lonlat_edges: bool = False):
        assert len(x_vertices) == len(y_vertices)
        _num_edges_per_cell: cython.int[:] = _np.ascontiguousarray(num_edges_per_cell, dtype=_np.intc)
        _x_vertices: cython.double[:] = _np.ascontiguousarray(x_vertices, dtype=_np.double)
        _y_vertices: cython.double[:] = _np.ascontiguousarray(y_vertices, dtype=_np.double)
        _cell_to_edge: cython.int[:] = _np.ascontiguousarray(cell_to_edge, dtype=_np.intc)
        _edge_to_vertex: cython.int[:] = _np.ascontiguousarray(edge_to_vertex, dtype=_np.intc)
        ptr: cython.pointer[c.yac_basic_grid]
        name_bytes = name.encode()
        _name: cython.p_const_char = name_bytes
        nbr_vertices: cython.size_t = len(x_vertices)
        nbr_cells: cython.size_t = len(num_edges_per_cell)
        nbr_edges: cython.size_t = _np.max(_cell_to_edge) + 1
        if lonlat_edges:
            logger.info("calling yac_basic_grid_unstruct_edge_ll_new")
            with cython.nogil:
                ptr = c.yac_basic_grid_unstruct_edge_ll_new(
                    _name,
                    nbr_vertices,
                    nbr_cells,
                    nbr_edges,
                    cython.cast(cython.p_int, cython.address(_num_edges_per_cell[0])),
                    cython.cast(cython.p_double, cython.address(_x_vertices[0])),
                    cython.cast(cython.p_double, cython.address(_y_vertices[0])),
                    cython.cast(cython.p_int, cython.address(_cell_to_edge[0])),
                    cython.cast(cython.p_int, cython.address(_edge_to_vertex[0])))
        else:
            logger.info("calling yac_basic_grid_unstruct_edge_new")
            with cython.nogil:
                ptr = c.yac_basic_grid_unstruct_edge_new(
                    _name,
                    nbr_vertices,
                    nbr_cells,
                    nbr_edges,
                    cython.cast(cython.p_int, cython.address(_num_edges_per_cell[0])),
                    cython.cast(cython.p_double, cython.address(_x_vertices[0])),
                    cython.cast(cython.p_double, cython.address(_y_vertices[0])),
                    cython.cast(cython.p_int, cython.address(_cell_to_edge[0])),
                    cython.cast(cython.p_int, cython.address(_edge_to_vertex[0])))

        return BasicGrid.from_ptr(ptr)

    @classmethod
    def empty(cls, name: str):
        logger.info("calling yac_basic_grid_empty_new")
        ptr: cython.pointer[c.yac_basic_grid] = c.yac_basic_grid_empty_new(
                                                name.encode())
        return BasicGrid.from_ptr(ptr)

    @classmethod
    def from_uxgrid(cls,
                    name: str,
                    uxgrid,
                    def_edges: bool = False,
                    lonlat_edges: bool = False):
        from uxarray import INT_FILL_VALUE
        if def_edges:
            cell_to_edge = _np.asarray(uxgrid.face_edge_connectivity).reshape((-1,), order="C")
            cell_to_edge = cell_to_edge[cell_to_edge != INT_FILL_VALUE]
            edge_to_vertex = _np.asarray(uxgrid.edge_node_connectivity).reshape((-1,), order="C")
            edge_to_vertex = edge_to_vertex[edge_to_vertex != INT_FILL_VALUE]
            grid = cls.unstruct_edge_new(
                name,
                uxgrid.n_nodes_per_face, # n_nodes_per_face == n_edges_per_face (2D)
                _np.deg2rad(uxgrid.node_lon),
                _np.deg2rad(uxgrid.node_lat),
                cell_to_edge,
                edge_to_vertex,
                lonlat_edges=lonlat_edges)
        else:
            cell_to_vertex = _np.asarray(uxgrid.face_node_connectivity).reshape((-1,), order="C")
            cell_to_vertex = cell_to_vertex[cell_to_vertex != INT_FILL_VALUE]
            grid = cls.unstruct_new(
                name,
                uxgrid.n_nodes_per_face, # n_nodes_per_face == n_edges_per_face (2D)
                _np.deg2rad(uxgrid.node_lon),
                _np.deg2rad(uxgrid.node_lat),
                cell_to_vertex,
                lonlat_edges=lonlat_edges)
        grid.set_global_index(c.YAC_LOC_CELL, range(uxgrid.n_face))
        grid.set_global_index(c.YAC_LOC_EDGE, range(uxgrid.n_edge))
        grid.set_global_index(c.YAC_LOC_CORNER, range(uxgrid.n_node))
        return grid


@cython.cclass
class InterpField:
    _interp_field: c.yac_interp_field
    _basic_grid: BasicGrid

    def __init__(self,
                 coordinates: Coordinates,
                 mask: Mask = None):
        self._basic_grid = coordinates.basic_grid
        self._interp_field.location = coordinates.location
        self._interp_field.coordinates_idx = coordinates.coord_idx
        masks_idx = SIZE_MAX
        if mask is not None:
            assert mask.location == coordinates.location, \
                "coordinates and mask have different location"
            masks_idx = mask.mask_idx
        self._interp_field.masks_idx = masks_idx

    def __str__(self):
        return f"yac_interp_field(grid={self._basic_grid}, location={self.location}, coord_idx={self._interp_field.coordinates_idx}, mask_idx={self._interp_field.masks_idx})"

    @property
    def location(self):
        return self._interp_field.location

    @property
    def basic_grid(self):
        return self._basic_grid


@cython.cclass
class DistGridPair:
    _ptr: cython.pointer[c.yac_dist_grid_pair]
    _str: str

    def __init__(self, grid_a: BasicGrid,
                 grid_b: BasicGrid,
                 comm=None):
        c_comm: c.MPI_Comm = c.MPI_COMM_NULL
        get_c_comm(comm, cython.address(c_comm))
        logger.info("calling yac_dist_grid_pair_new")
        self._ptr = c.yac_dist_grid_pair_new(grid_a._ptr, grid_b._ptr, c_comm)
        self._str = f"yac_dist_grid_pair(grid_a={grid_a}, grid_b={grid_b}"

    def __str__(self):
        return self._str

    def __del__(self):
        logger.info("calling yac_dist_grid_pair_delete")
        c.yac_dist_grid_pair_delete(self._ptr)


@cython.cclass
class InterpGrid:
    _ptr: cython.pointer[c.yac_interp_grid]
    _src_field: InterpField
    _tgt_field: InterpField

    def __init__(self,
                 grid_pair: DistGridPair,
                 src_field: InterpField,  # TODO: support multiple src_fields
                 tgt_field: InterpField):
        src_grid_name = src_field._basic_grid.name
        tgt_grid_name = tgt_field._basic_grid.name
        logger.info("calling yac_interp_grid_new")
        self._ptr = c.yac_interp_grid_new(
            grid_pair._ptr,
            src_grid_name.encode(), tgt_grid_name.encode(),
            1, cython.address(src_field._interp_field),
            tgt_field._interp_field)
        self._src_field = src_field
        self._tgt_field = tgt_field

    def __str__(self):
        return f"yac_interp_grid(src_field={self._src_field}, tgt_field={self._tgt_field})"

    def __del__(self):
        logger.info("calling yac_interp_grid_delete")
        c.yac_interp_grid_delete(self._ptr)


@cython.cclass
class InterpolationStack:
    _ptr: cython.pointer[c.yac_interp_stack_config]
    interpolation_register = {}

    def __init__(self):
        logger.info("calling yac_interp_stack_config_new")
        self._ptr = c.yac_interp_stack_config_new()

    @classmethod
    def from_list(cls, interp_list):
        interp_stack = InterpolationStack()
        interp_list = [(t, {}) if type(t) is str else t for t in interp_list]
        for name, kwargs in interp_list:
            interp_stack.add(name, **kwargs)
        return interp_stack

    def __del__(self):
        logger.info("calling yac_interp_stack_config_delete")
        c.yac_interp_stack_config_delete(self._ptr)

    def register_interpolation(name):
        def _register(method):
            InterpolationStack.interpolation_register[name] = method
            return method
        return _register

    def add(self, name, *args, **kwargs):
        self.interpolation_register[name](self, *args, **kwargs)

    @register_interpolation("average")
    def add_average(self,
                    weight_type: c.yac_interp_avg_weight_type | str = c.YAC_INTERP_AVG_WEIGHT_TYPE_DEFAULT,
                    partial_coverage: bool = c.YAC_INTERP_AVG_PARTIAL_COVERAGE_DEFAULT):
        if isinstance(weight_type, str):
            weight_type = getattr(c.yac_interp_avg_weight_type, weight_type)
        logger.info("calling yac_interp_stack_config_add_average")
        c.yac_interp_stack_config_add_average(
            self._ptr, weight_type, partial_coverage)

    @register_interpolation("ncc")
    def add_ncc(self,
                weight_type: c.yac_interp_ncc_weight_type | str = c.YAC_INTERP_NCC_WEIGHT_TYPE_DEFAULT,
                partial_coverage: bool = c.YAC_INTERP_NCC_PARTIAL_COVERAGE_DEFAULT):
        if isinstance(weight_type, str):
            weight_type = getattr(c.yac_interp_ncc_weight_type, weight_type)
        logger.info("calling yac_interp_stack_config_add_ncc")
        c.yac_interp_stack_config_add_ncc(
          self._ptr, weight_type, partial_coverage)

    @register_interpolation("dnn")
    def add_dnn(self,
                weight_type: c.yac_interp_dnn_weight_type | str = c.YAC_INTERP_DNN_WEIGHT_DEFAULT,
                search_distance_type: c.yac_interp_dnn_search_distance_type | str = c.YAC_INTERP_DNN_SEARCH_DISTANCE_TYPE_DEFAULT,
                search_distance: float = c.YAC_INTERP_DNN_SEARCH_DISTANCE_DEFAULT,
                scale: float = c.YAC_INTERP_DNN_SCALE_DEFAULT):
        if isinstance(weight_type, str):
            weight_type = getattr(c.yac_interp_dnn_weight_type, weight_type)
        if isinstance(search_distance_type, str):
            search_distance_type = getattr(c.yac_interp_dnn_search_distance_type, search_distance_type)
        logger.info("calling yac_interp_stack_config_add_dnn")
        c.yac_interp_stack_config_add_dnn(
            self._ptr, weight_type, search_distance_type, search_distance, scale)

    @register_interpolation("nnn")
    def add_nnn(self,
                nnn_type: c.yac_interp_nnn_weight_type | str = c.YAC_INTERP_NNN_WEIGHTED_DEFAULT,
                n: int = c.YAC_INTERP_NNN_N_DEFAULT,
                max_search_distance: float = c.YAC_INTERP_NNN_MAX_SEARCH_DISTANCE_DEFAULT,
                scale: float = c.YAC_INTERP_NNN_GAUSS_SCALE_DEFAULT,
                ):
        if isinstance(nnn_type, str):
            nnn_type = getattr(c.yac_interp_nnn_weight_type, nnn_type)
        logger.info("calling yac_interp_stack_config_add_nnn")
        c.yac_interp_stack_config_add_nnn(
            self._ptr, nnn_type, n, max_search_distance, scale)

    @register_interpolation("conservative")
    def add_conservative(self,
                         order: int = c.YAC_INTERP_CONSERV_ORDER_DEFAULT,
                         enforced_conserv: bool = c.YAC_INTERP_CONSERV_ENFORCED_CONSERV_DEFAULT,
                         partial_coverage: bool = c.YAC_INTERP_CONSERV_PARTIAL_COVERAGE_DEFAULT,
                         normalisation: c.yac_interp_method_conserv_normalisation | str = c.YAC_INTERP_CONSERV_NORMALISATION_DEFAULT
                         ):
        assert order in {1, 2}, "Invalid order"
        if isinstance(normalisation, str):
            normalisation = getattr(c.yac_interp_method_conserv_normalisation, normalisation)
        logger.info("calling yac_interp_stack_config_add_conservative")
        c.yac_interp_stack_config_add_conservative(
            self._ptr, order, enforced_conserv, partial_coverage, normalisation)

    @register_interpolation("source_to_target_map")
    def add_source_to_target_map(self,
                                 spread_distance: float = c.YAC_INTERP_SPMAP_SPREAD_DISTANCE_DEFAULT,
                                 max_search_distance: float = c.YAC_INTERP_SPMAP_MAX_SEARCH_DISTANCE_DEFAULT,
                                 weight_type: c.yac_interp_spmap_weight_type | str = c.YAC_INTERP_SPMAP_WEIGHTED_DEFAULT,
                                 scale_type: c.yac_interp_spmap_scale_type | str = c.YAC_INTERP_SPMAP_SCALE_TYPE_DEFAULT,
                                 src_sphere_radius: float = 0.0,
                                 src_filename: str | None = None,
                                 src_varname: str | None = None,
                                 src_min_global_id: int = c.YAC_INTERP_SPMAP_MIN_GLOBAL_ID_DEFAULT,
                                 tgt_sphere_radius: float = 0.0,
                                 tgt_filename: str | None = None,
                                 tgt_varname: str | None = None,
                                 tgt_min_global_id: int = c.YAC_INTERP_SPMAP_MIN_GLOBAL_ID_DEFAULT,
                                 ):
        _src_filename: cython.p_const_char = cython.NULL
        _src_varname: cython.p_const_char = cython.NULL
        _tgt_filename: cython.p_const_char = cython.NULL
        _tgt_varname: cython.p_const_char = cython.NULL
        if src_filename is not None:
            src_filename_bytes = bytes(src_filename)
            _src_filename = src_filename_bytes
        if src_varname is not None:
            src_varname_bytes = bytes(src_varname)
            _src_varname = src_varname_bytes
        if tgt_filename is not None:
            tgt_filename_bytes = bytes(tgt_filename)
            _tgt_filename = tgt_filename_bytes
        if src_varname is not None:
            src_varname_bytes = bytes(src_varname)
            _src_varname = src_varname_bytes
        if isinstance(weight_type, str):
            weight_type = getattr(c.yac_interp_spmap_weight_type, weight_type)
        if isinstance(scale_type, str):
            scale_type = getattr(c.yac_interp_spmap_scale_type, scale_type)
        logger.info("calling yac_interp_stack_config_add_spmap")
        c.yac_interp_stack_config_add_spmap(
            self._ptr, spread_distance, max_search_distance, weight_type,
            scale_type, src_sphere_radius, _src_filename, _src_varname,
            src_min_global_id, tgt_sphere_radius, _tgt_filename, _tgt_varname,
            tgt_min_global_id)

    @register_interpolation("fixed")
    def add_fixed(self, value: float):
        logger.info("calling yac_interp_stack_config_add_fixed")
        c.yac_interp_stack_config_add_fixed(self._ptr, value)

    @register_interpolation("user_file")
    def add_user_file(self,
                      filename: str | None = None,
                      on_missing_file: c.yac_interp_file_on_missing_file | str = c.YAC_INTERP_FILE_ON_MISSING_FILE_DEFAULT,
                      on_success: c.yac_interp_file_on_success | str = c.YAC_INTERP_FILE_ON_SUCCESS_DEFAULT):
        _filename: cython.p_const_char = cython.NULL
        if filename is not None:
            filename_bytes = filename.encode()
            _filename = filename_bytes
        if isinstance(on_missing_file, str):
            on_missing_file = getattr(c.yac_interp_file_on_missing_file, on_missing_file)
        if isinstance(on_success, str):
            on_success = getattr(c.yac_interp_file_on_success, on_success)
        logger.info("calling yac_interp_stack_config_add_user_file")
        c.yac_interp_stack_config_add_user_file(
            self._ptr, _filename, on_missing_file, on_success)

    @register_interpolation("check")
    def add_check(self,
                  constructor_key: str = _decode(c.YAC_INTERP_CHECK_CONSTRUCTOR_KEY_DEFAULT),
                  do_search_key: str = _decode(c.YAC_INTERP_CHECK_DO_SEARCH_KEY_DEFAULT)):
        logger.info("calling yac_interp_stack_config_add_check")
        c.yac_interp_stack_config_add_check(
            self._ptr, constructor_key.encode(), do_search_key.encode())

    @register_interpolation("bernstein_bezier")
    def add_bernstein_bezier(self):
        logger.info("calling yac_interp_stack_config_add_hcsbb")
        c.yac_interp_stack_config_add_hcsbb(self._ptr)

    @register_interpolation("rbf")
    def add_rbf(self,
                n: int = c.YAC_INTERP_RBF_N_DEFAULT,
                max_search_distance: float = c.YAC_INTERP_RBF_MAX_SEARCH_DISTANCE_DEFAULT,
                scale: float = c.YAC_INTERP_RBF_SCALE_DEFAULT,
                rbf_kernel: int = c.YAC_INTERP_RBF_KERNEL_DEFAULT
                ):
        logger.info("calling yac_interp_stack_config_add_rbf")
        c.yac_interp_stack_config_add_rbf(
          self._ptr, n, max_search_distance, scale)

    @register_interpolation("creep")
    def add_creep(self,
                  creep_distance: int = c.YAC_INTERP_CREEP_DISTANCE_DEFAULT):
        logger.info("calling yac_interp_stack_config_add_creep")
        c.yac_interp_stack_config_add_creep(self._ptr, creep_distance)

    def add_from_config(self,
                        config: InterpMethodConfig):
        """Add a method config object to this interpolation stack.

        The stack takes ownership of the config; it must not be used
        (or deleted) after this call.
        """
        logger.info("calling yac_interp_stack_config_add")
        c.yac_interp_stack_config_add(self._ptr, config._ptr)
        config._ptr = cython.NULL  # prevent double-free

    # This method should eventually replace `add`
    def add_method(self, method, **kwargs):
        cfg = InterpMethodConfig(method, **kwargs)
        self.add_from_config(cfg)


@cython.cclass
class InterpMethodConfig:
    """User-oriented wrapper around a YAC interpolation method configuration.

    Typical usage::

        cfg = InterpMethodConfig("nnn")
        cfg.set_param_int("n", 8)
        cfg.set_param_str("weighted", "gauss_weighted")
        stack = InterpolationStack()
        stack.add_from_config(cfg)
    """
    _ptr: cython.pointer[c.yac_interp_method_config]

    def __init__(self, method_name: str, **kwargs):
        method_name_bytes = method_name.encode()
        logger.info("calling yac_interp_method_config_default_from_name_new")
        self._ptr = c.yac_interp_method_config_default_from_name_new(
            method_name_bytes)
        for k, v in kwargs.items():
            self.set_param(k, v)

    def __del__(self):
        if self._ptr != cython.NULL:
            logger.info("calling yac_interp_method_config_delete")
            c.yac_interp_method_config_delete(self._ptr)
            self._ptr = cython.NULL

    def set_param_str(self, path: str, value: str):
        """Set a parameter by dot-separated path from a string value."""
        logger.info("calling yac_interp_method_config_set_param_str")
        c.yac_interp_method_config_set_param_str(
            self._ptr, path.encode(), value.encode())

    def set_param_int(self, path: str, value: int):
        """Set a scalar integer parameter by dot-separated path."""
        logger.info("calling yac_interp_method_config_set_param_int")
        c.yac_interp_method_config_set_param_int(self._ptr, path.encode(), value)

    def set_param_dble(self, path: str, value: float):
        """Set a scalar double parameter by dot-separated path."""
        logger.info("calling yac_interp_method_config_set_param_dble")
        c.yac_interp_method_config_set_param_dble(self._ptr, path.encode(), value)

    def set_param(self, path: str, value: str | int | float | dict | list):
        """Set a parameter by dot-separated path, dispatching on type."""
        if isinstance(value, str):
            self.set_param_str(path, value)
        elif isinstance(value, int):
            self.set_param_int(path, value)
        elif isinstance(value, float):
            self.set_param_dble(path, value)
        elif isinstance(value, dict):
            for k, v in value.items():
                self.set_param(path + "." + k, v)
        elif isinstance(value, list):
            for v in value:
                i = self.append_list_element(path)
                self.set_param(path + "." + str(i), v)
        else:
            raise TypeError(f"Unsupported type {type(value)} for set_param")

    def get_param_int(self, path: str) -> int:
        """Get the integer value of a parameter by dot-separated path."""
        logger.info("calling yac_interp_method_config_get_param_int")
        return c.yac_interp_method_config_get_param_int(self._ptr, path.encode())

    def get_param_dble(self, path: str) -> float:
        """Get the double value of a parameter by dot-separated path."""
        logger.info("calling yac_interp_method_config_get_param_dble")
        return c.yac_interp_method_config_get_param_dble(self._ptr, path.encode())

    def get_param_str(self, path: str) -> str:
        """Get the string value of a parameter by dot-separated path."""
        raw: cython.p_char
        logger.info("calling yac_interp_method_config_get_param_str")
        raw = c.yac_interp_method_config_get_param_str(self._ptr, path.encode())
        result = raw.decode()
        free(raw)
        return result

    def get_list_size(self, path: str) -> int:
        """Return the number of elements in the list parameter at *path*."""
        logger.info("calling yac_interp_method_config_get_list_size")
        return c.yac_interp_method_config_get_list_size(self._ptr, path.encode())

    def append_list_element(self, path: str) -> int:
        """Append a default element to the list parameter at *path*.

        Returns the zero-based index of the newly appended element so that its
        sub-parameters can be set with paths like ``"listname.<index>.subparam"``.
        """
        logger.info("calling yac_interp_method_config_append_list_element")
        return c.yac_interp_method_config_append_list_element(
            self._ptr, path.encode())


@cython.cclass
class InterpWeights:
    _ptr: cython.pointer[c.yac_interp_weights]
    _num_src_points: object
    _num_tgt_points: object

    def __init__(self):
        raise TypeError("This class cannot be instantiated directly.")

    @staticmethod
    @cython.cfunc
    def from_ptr(
        interp_weights_ptr: cython.pointer[c.yac_interp_weights],
        num_src_points: int, num_tgt_points: int
    ) -> InterpWeights:
        interp_weights: InterpWeights = InterpWeights.__new__(InterpWeights)
        interp_weights._ptr = interp_weights_ptr
        interp_weights._num_src_points = num_src_points
        interp_weights._num_tgt_points = num_tgt_points
        return interp_weights

    def write_to_file(self,
                      filename: str,
                      src_grid_name: str = "src_grid",
                      tgt_grid_name: str = "tgt_grid",
                      num_global_src_points: int = 0,  ## global size, only needed for oasis
                      num_global_tgt_points: int = 0,  ## global size, only needed for oasis
                      on_existing=c.YAC_WEIGHT_FILE_ERROR,
                      ):
        filename_bytes = filename.encode()
        src_grid_name_bytes = src_grid_name.encode()
        tgt_grid_name_bytes = tgt_grid_name.encode()
        filename_cstr: cython.p_const_char = filename_bytes
        src_grid_name_cstr: cython.p_const_char = src_grid_name_bytes
        tgt_grid_name_cstr: cython.p_const_char = tgt_grid_name_bytes
        _ptr: cython.pointer[c.yac_interp_weights] = self._ptr
        num_global_src_points_c: cython.int = num_global_src_points
        num_global_tgt_points_c: cython.int = num_global_tgt_points
        on_existing_c: c.yac_weight_file_on_existing = on_existing
        logger.info("calling yac_interp_weights_write_to_file")
        with cython.nogil:
            c.yac_interp_weights_write_to_file(
                _ptr,
                filename_cstr,
                src_grid_name_cstr,
                tgt_grid_name_cstr,
                num_global_src_points_c,
                num_global_tgt_points_c,
                on_existing_c)

    def get_interpolation(self,
                          reorder: c.yac_interp_weights_reorder_type = c.YAC_MAPPING_ON_SRC,
                          collection_size: int | None = None,
                          frac_mask_fallback_value: float | None = None,
                          scaling_factor: float = 1.0,
                          scaling_summand: float = 0.0,
                          yaxt_exchanger_name: str | None = None,
                          is_source: bool = True,
                          is_target: bool = True,
                          collection_selection: Sequence[int] | None = None):
        assert (collection_size is not None) ^ (collection_selection is not None), \
          "Either collection_size or collection_selection must be provided"
        if collection_size is not None:
            collection_selection = list(range(collection_size))
        collection_size = len(collection_selection)

        coll_sel: cython.pointer[c.yac_collection_selection]
        config: cython.pointer[c.yac_interpolation_gen_config] = c.yac_interpolation_gen_config_new()
        coll_sel_np: cython.size_t[:] = _np.ascontiguousarray(collection_selection, dtype=_np.uintp)
        c.yac_interpolation_gen_config_set_reorder(config, reorder)

        coll_sel = c.yac_collection_selection_new(
            collection_size,
            cython.cast(cython.p_size_t, cython.address(coll_sel_np[0])))
        c.yac_interpolation_gen_config_set_collection_selection(config, coll_sel)
        c.yac_collection_selection_delete(coll_sel)

        if frac_mask_fallback_value is not None:
            c.yac_interpolation_gen_config_set_frac_mask_fallback_value(
              config, frac_mask_fallback_value)
        c.yac_interpolation_gen_config_set_scaling_factor(config, scaling_factor)
        c.yac_interpolation_gen_config_set_scaling_summand(
          config, scaling_summand)
        if yaxt_exchanger_name is not None:
            c.yac_interpolation_gen_config_set_yaxt_exchanger_name(
              config, yaxt_exchanger_name.encode())

        logger.info("calling yac_interp_weights_get_interpolation_ext")
        interp_ptr: cython.pointer[c.yac_interpolation] = c.yac_interp_weights_get_interpolation_ext(
            self._ptr, config, is_source, is_target)

        c.yac_interpolation_gen_config_delete(config)
        return Interpolation.from_ptr(interp_ptr,
                                      self._num_src_points,
                                      self._num_tgt_points,
                                      collection_size,
                                      )


def do_search(interpolation_stack: InterpolationStack, interp_grid: InterpGrid):
    interpstack: cython.pointer[cython.pointer[c.interp_method]] = \
        c.yac_interp_stack_config_generate(interpolation_stack._ptr)
    w: cython.pointer[c.yac_interp_weights]
    with cython.nogil:
        w = c.yac_interp_method_do_search(interpstack, interp_grid._ptr)
    logger.info("calling yac_interp_method_delete")
    c.yac_interp_method_delete(interpstack)
    free(interpstack)

    src_loc = interp_grid._src_field.location
    num_src_points = interp_grid._src_field._basic_grid.get_data_size(src_loc)

    tgt_loc = interp_grid._tgt_field.location
    num_tgt_points = interp_grid._tgt_field._basic_grid.get_data_size(tgt_loc)

    return InterpWeights.from_ptr(w, num_src_points, num_tgt_points)


def compute_weights(interpolation_stack: InterpolationStack,
                    src_field: InterpField | None,
                    tgt_field: InterpField | None,
                    comm=None):
    dgp = DistGridPair(src_field.basic_grid, tgt_field.basic_grid)
    ig = InterpGrid(dgp, src_field, tgt_field)
    return do_search(interpolation_stack, ig)


@cython.cfunc
@cython.boundscheck(False)
def fill_pointer_array(array) -> cython.p_void:
    view1d: cython.double[::1]
    if len(array.shape) == 1:
        view1d = array
        return cython.address(view1d[0])
    ptr: cython.pointer[cython.p_void] = cython.cast(
        cython.pointer[cython.p_void],
        malloc(array.shape[0] * cython.sizeof(cython.p_void)))
    i: cython.int
    for i in range(array.shape[0]):
        slic = array[i, ...]
        assert slic.base is not None
        ptr[i] = fill_pointer_array(slic)
    return ptr


@cython.cfunc
def free_pointer_array(ptr: cython.p_void, shape) -> cython.void:
    i: cython.int
    if len(shape) > 1:
        for i in range(shape[0]):
            free_pointer_array(cython.cast(cython.pointer[cython.p_void], ptr)[i],
                               shape[1:])
        free(ptr)


@cython.cclass
class Interpolation:
    _ptr: cython.pointer[c.yac_interpolation]
    _collection_size: cython.int
    _num_src_points: object
    _num_tgt_points: object

    def __init__(self):
        raise TypeError("This class cannot be instantiated directly.")

    @staticmethod
    @cython.cfunc
    def from_ptr(
        interpolation_ptr: cython.pointer[c.yac_interpolation],
        num_src_points, num_tgt_points, collection_size
    ) -> Interpolation:
        interp: Interpolation = Interpolation.__new__(Interpolation)
        interp._ptr = interpolation_ptr
        interp._num_src_points = num_src_points
        interp._num_tgt_points = num_tgt_points
        interp._collection_size = collection_size
        return interp

    def __call__(
        self, src=None, *, tgt: _npt.NDArray[_np.float64] | None = None,
        frac_mask=None):
        _src: cython.ppp_double = cython.NULL
        _frac_masks: cython.ppp_double = cython.NULL
        _tgt: cython.pp_double = cython.NULL
        if src is not None:
            src = src.reshape(
                (-1 if self._num_src_points else len(src), 1,
                 self._num_src_points))
            _src = cython.cast(cython.ppp_double, fill_pointer_array(src))
        if frac_mask is not None:
            frac_mask = frac_mask.reshape(
                (-1 if self._num_src_points else len(frac_mask), 1,
                 self._num_src_points))
            _frac_masks = cython.cast(cython.ppp_double, fill_pointer_array(frac_mask))

        if tgt is None:
            tgt = _np.full(
                (self._collection_size, self._num_tgt_points), _np.nan,
                dtype=_np.double)
        tgt = tgt.reshape(self._collection_size, self._num_tgt_points)
        _tgt = cython.cast(cython.pp_double, fill_pointer_array(tgt))

        logger.info("calling yac_interpolation_execute_frac")
        with cython.nogil:
            c.yac_interpolation_execute_frac(self._ptr, _src, _frac_masks, _tgt)
        if src is not None:
            free_pointer_array(_src, src.shape)
        if frac_mask is not None:
            free_pointer_array(_frac_masks, frac_mask.shape)
        free_pointer_array(_tgt, tgt.shape)
        return tgt

    @coroutine
    def execute_async(
        self, src=None, *, tgt: _npt.NDArray[_np.float64] | None = None,
        frac_mask=None):
        _src: cython.ppp_double = cython.NULL
        _frac_masks: cython.ppp_double = cython.NULL
        _tgt: cython.pp_double = cython.NULL
        if src is not None:
            src = src.reshape(
                (-1 if self._num_src_points else len(src), 1,
                 self._num_src_points))
            _src = cython.cast(cython.ppp_double, fill_pointer_array(src))
        if frac_mask is not None:
            frac_mask = frac_mask.reshape(
                (-1 if self._num_src_points else len(frac_mask), 1,
                 self._num_src_points))
            _frac_masks = cython.cast(cython.ppp_double, fill_pointer_array(frac_mask))

        if tgt is None:
            tgt = _np.full(
                (self._collection_size, self._num_tgt_points), _np.nan,
                dtype=_np.double)
        tgt = tgt.reshape(self._collection_size, self._num_tgt_points)
        _tgt = cython.cast(cython.pp_double, fill_pointer_array(tgt))

        # wait until put buffer is free
        while c.yac_interpolation_execute_put_test(self._ptr) == 0:
            yield

        with cython.nogil:
            c.yac_interpolation_execute_put_frac(self._ptr, _src, _frac_masks)
            c.yac_interpolation_execute_get_async(self._ptr, _tgt)

        # wait for the data
        while c.yac_interpolation_execute_get_test(self._ptr) == 0:
            yield

        if src is not None:
            free_pointer_array(_src, src.shape)
        if frac_mask is not None:
            free_pointer_array(_frac_masks, frac_mask.shape)
        free_pointer_array(_tgt, tgt.shape)
        return tgt


def get_io_ranks(comm=None):
    """
    Returns a list of ranks designated for I/O operations in the given
    communicator.
    """
    c_comm: c.MPI_Comm = c.MPI_COMM_NULL
    get_c_comm(comm, cython.address(c_comm))
    io_rank_idx = cython.declare(cython.int)
    io_ranks_ptr = cython.declare(cython.p_int)
    num_io_ranks = cython.declare(cython.int)
    logger.info("calling yac_get_io_ranks")
    with cython.nogil:
        c.yac_get_io_ranks(
            c_comm, cython.address(io_rank_idx), cython.address(io_ranks_ptr),
            cython.address(num_io_ranks))
    io_ranks = [io_ranks_ptr[i] for i in range(num_io_ranks)]
    free(io_ranks_ptr)
    # a rank that does no I/O has no position in the list
    return bool(io_rank_idx >= 0), io_ranks


if c.Py_AtExit(c.yac_mpi_finalize) < 0:
    warn("could not register yac_mpi_finalize with Py_AtExit()")
